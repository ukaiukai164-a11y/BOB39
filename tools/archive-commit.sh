#!/usr/bin/env bash
# Read objects from the checkout without its replacement refs or export attributes.
set -euo pipefail
objects=$(git -C "$1" rev-parse --path-format=absolute --git-path objects)
shift
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
clean_git=(env -i "PATH=$PATH" GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null GIT_ATTR_NOSYSTEM=1 GIT_NO_REPLACE_OBJECTS=1)
"${clean_git[@]}" git init --quiet --bare --template= "$scratch"
"${clean_git[@]}" "GIT_OBJECT_DIRECTORY=$objects" git --git-dir="$scratch" -c core.attributesFile=/dev/null archive "$@"
