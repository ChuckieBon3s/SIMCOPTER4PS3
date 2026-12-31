#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p core-c-check
exec > >(tee core-c-check/build.log) 2>&1
if [[ $# -gt 0 ]]; then OUT="$PWD/build" bash lift.sh "$@"; fi
cd build
bash full/ppu_units.sh
while read -r f; do test -s "$f"; done <full/list
echo OK
