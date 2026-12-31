#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-build}
mkdir -p "$out"
cp -R ps3_platform/{env.sh,src,geometry} upstream_compat/include "$out/"
mkdir -p "$out/full" "$out/vendor"
cp -R ps3_platform/source/. "$out/full/"
cp -R third_party/. "$out/vendor/"
