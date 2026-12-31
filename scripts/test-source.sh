#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
for f in *.sh scripts/*.sh ps3_platform/source/*.sh; do bash -n "$f"; done
python3 -m unittest discover -s tests -p test_disc.py
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
bash scripts/stage-platform.sh "$tmp"
for f in full/runtime.c full/screen.c vendor/sdl2lite/sdl2lite.c include/recomp_types.h src/portlog.c; do test -s "$tmp/$f"; done
test "$(wc -l < "$tmp/full/list")" -eq 110
echo 'OK - source checks'
