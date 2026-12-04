#!/usr/bin/env bash
# Replay the host CI tests from a commit with the same Ubuntu userspace.
set -euo pipefail
case "${1:-}" in
    gcc) cxx=g++-13; mode=Release; flags='' ;;
    clang) cxx=clang++-18; mode=Debug; flags='-fsanitize=address,undefined -fno-omit-frame-pointer' ;;
    *) echo "Usage: bash tools/test-host.sh {gcc|clang}" >&2; exit 2 ;;
esac
repo=$(git -C "$(dirname -- "$0")" rev-parse --show-toplevel)
commit=$(git -C "$repo" rev-parse --verify HEAD)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/context"
base=ubuntu-base-24.04.5-base-amd64.tar.gz
url=https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release
curl --fail --location --retry 2 "$url/$base" -o "$work/context/base.tar.gz"
printf '%s  %s\n' e77b6f10c2590cef872b33ee9f635a0e3fd1f57fb074c0e52b5c7f56147a0c86 "$work/context/base.tar.gz" | sha256sum --check
cp /etc/ssl/certs/ca-certificates.crt "$work/context/bootstrap-ca.crt"
# No checkout, runner credentials or local harness is sent to the image builder.
docker build --platform linux/amd64 --iidfile "$work/image" -f - "$work/context" <<'DOCKERFILE'
FROM scratch
ADD base.tar.gz /
COPY bootstrap-ca.crt /tmp/bootstrap-ca.crt
RUN rm -f /etc/apt/sources.list.d/ubuntu.sources && \
    for suite in noble noble-updates noble-security; do \
        echo "deb [check-valid-until=no signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] https://snapshot.ubuntu.com/ubuntu/20261201T000000Z $suite main universe"; \
    done > /etc/apt/sources.list && \
    apt-get -o Acquire::https::CAInfo=/tmp/bootstrap-ca.crt update && \
    DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::https::CAInfo=/tmp/bootstrap-ca.crt install -y --no-install-recommends \
        g++-13 clang-18 libclang-rt-18-dev cmake ninja-build python3 && \
    rm -rf /var/lib/apt/lists/* /tmp/bootstrap-ca.crt
DOCKERFILE

printf 'Host source %s; runner %s %s\n' "$commit" "${ImageOS:-local}" "${ImageVersion:-}"
# Only tracked source enters this temporary, offline and unprivileged process.
bash "$repo/tools/archive-commit.sh" "$repo" "$commit" | docker run --rm -i --platform linux/amd64 \
    --network=none --cap-drop=ALL --read-only --user 65534:65534 --tmpfs /tmp:exec \
    -e CXX="$cxx" -e BUILD_TYPE="$mode" -e BOB39_FLAGS="$flags" -e UBSAN_OPTIONS=halt_on_error=1 \
    "$(cat "$work/image")" sh -ec '
        cd /tmp
        mkdir source
        tar -xf - -C source
        "$CXX" --version
        cmake --version
        ninja --version
        python3 --version
        cmake -G Ninja -S source -B build -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -DCMAKE_CXX_FLAGS="$BOB39_FLAGS"
        cmake --build build --parallel 2
        ctest --test-dir build --output-on-failure
    '
