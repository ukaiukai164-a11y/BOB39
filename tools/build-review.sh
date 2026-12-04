#!/usr/bin/env bash
# Build the configuration A review package from committed sources on Linux x86-64.
set -euo pipefail
if [[ $# != 4 ]]; then
    echo "Usage: bash tools/build-review.sh NEW_OUTPUT_DIR SDK_CHECKOUT PICOTOOL_CHECKOUT ARM_TOOLCHAIN_TAR_XZ" >&2
    exit 2
fi
export LC_ALL=C
dest=$(realpath -m -- "$1")
sdk_repo=$(realpath -- "$2")
picotool_repo=$(realpath -- "$3")
archive=$(realpath -- "$4")
repo=$(git -C "$(dirname -- "$0")" rev-parse --show-toplevel)
commit=$(git -C "$repo" rev-parse --verify HEAD)
sdk=079c6f39023649b154152db30f1d781e884879bc
converter=2041936441b48a3cc53ae3da9e805229fe8f4e18
arm=arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi
arm_sha=8f6903f8ceb084d9227b9ef991490413014d991874a1e34074443c2a72b14dbd

if [[ -e "$dest" || -L "$1" ]]; then
    echo "Choose a new output directory: $dest" >&2
    exit 2
fi
printf '%s  %s\n' "$arm_sha" "$archive" | sha256sum --check --strict
mkdir -p -- "$(dirname -- "$dest")"
work=$(mktemp -d -- "$(dirname -- "$dest")/.bob39-review.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
bundle=$work/package
mkdir -p "$work/sdk" "$work/picotool" "$bundle/licenses" "$bundle/inspection"
bash "$repo/tools/archive-commit.sh" "$sdk_repo" "$sdk" | tar -x -C "$work/sdk"
bash "$repo/tools/archive-commit.sh" "$picotool_repo" "$converter" | tar -x -C "$work/picotool"
tar -xJf "$archive" -C "$work"
bash "$repo/tools/archive-commit.sh" "$repo" --format=tar.gz --prefix=bob39/ --output="$bundle/source.tar.gz" "$commit"

# Ambient CC/CXX, flags and SDK platform overrides would change the build.
build_env=(env -i "PATH=$PATH" LC_ALL=C "GIT_CEILING_DIRECTORIES=$work")
"${build_env[@]}" cmake -S "$work/picotool" -B "$work/converter" -G Ninja -DPICOTOOL_NO_LIBUSB=1 \
    -DPICO_SDK_PATH="$work/sdk" -DCMAKE_INSTALL_PREFIX="$work/local"
"${build_env[@]}" cmake --build "$work/converter" --parallel 3
"${build_env[@]}" cmake --install "$work/converter"

for attempt in first second; do
    build=$work/$attempt/build
    mkdir "$work/$attempt"
    tar -xzf "$bundle/source.tar.gz" -C "$work/$attempt"
    "${build_env[@]}" cmake -S "$work/$attempt/bob39/firmware" -B "$build" -G Ninja \
        -DPICO_BOARD=pico2 -DCMAKE_BUILD_TYPE=Release -DPICO_SDK_PATH="$work/sdk" \
        -DPICO_TOOLCHAIN_PATH="$work/$arm" -Dpicotool_DIR="$work/local/lib/cmake/picotool"
    "${build_env[@]}" cmake --build "$build" --target bob39 --parallel 3
done
cmp "$work/first/build/bob39.uf2" "$work/second/build/bob39.uf2"
python3 "$work/first/bob39/tests/audit_arm.py" "$work/$arm/bin" "$work/first/build/bob39.elf"
"$work/local/bin/picotool" info -a "$work/first/build/bob39.uf2"
cp "$work/first/build/bob39.uf2" "$bundle/"
cp "$work/first/build/bob39.elf" "$work/first/build/bob39.elf.map" "$bundle/inspection/"
cp "$work/first/bob39/LICENSE" "$bundle/"
cp "$work/first/bob39/core/third_party/"*.txt "$bundle/licenses/"
cp "$work/first/bob39/tests/reference/monero-LICENSE.txt" "$bundle/licenses/"
cp "$work/sdk/LICENSE.TXT" "$bundle/licenses/PICO-SDK-LICENSE.txt"
cp "$work/picotool/LICENSE.TXT" "$bundle/licenses/picotool-LICENSE.txt"
cp "$work/$arm/license.txt" "$bundle/licenses/arm-toolchain.txt"

cd "$bundle"
printf '%s\n' "$commit" > SOURCE_COMMIT
{
    printf '%s\n' 'Board=pico2' 'Configuration=A' 'BuildType=Release' 'Generator=Ninja'
    printf 'PicoSDK=%s\npicotool=%s\nArmArchive=%s.tar.xz\nArmSHA256=%s\n' "$sdk" "$converter" "$arm" "$arm_sha"
    printf 'Host=%s\nRunnerImage=%s %s\n' "$(uname -sm)" "${ImageOS:-local}" "${ImageVersion:-}"
    cmake --version
    printf 'Ninja=%s\n' "$(ninja --version)"
    python3 --version
    "$work/$arm/bin/arm-none-eabi-g++" --version
    "$work/local/bin/picotool" version
} > BUILD_INFO
sha256sum bob39.uf2 SOURCE_COMMIT BUILD_INFO LICENSE source.tar.gz licenses/* inspection/* > SHA256SUMS
sha256sum --check --strict SHA256SUMS
mv -Tn -- "$bundle" "$dest"
test ! -d "$bundle"
echo "Verified review package: $dest"
