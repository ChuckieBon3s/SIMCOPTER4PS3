#!/usr/bin/env bash
# Supply v0.0.5 ps3_platform/source as reference. Run from project root.
set -euo pipefail
ref=$(realpath "$1")
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=. python3 -m unittest discover -s tests -p test_disc.py
for mode in optimized sanitized; do
 opts=(-O2 -Ips3_platform/source -Ips3_platform/src)
 if [[ $mode == sanitized ]]; then opts+=(-g -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie); export ASAN_OPTIONS=detect_leaks=0; fi
 gcc "${opts[@]}" -Ddd8_expand=old_expand -Ddd8_fill=old_fill -Ddd8_blt=old_blt -Ddd8_rgb=old_rgb -Ddd8_init=old_init -Ddd8_palette=old_palette -c "$ref/ddraw_port.c" -o "$t/ref.o"
 for test in tests/perf.c ps3_platform/source/test_ddraw.c tests/cache6.c tests/pace6.c; do
 gcc "${opts[@]}" -I"$ref" -DREFERENCE_WIDE="\"$ref/wide.inc\"" "$test" ps3_platform/source/ddraw_port.c "$t/ref.o" -o "$t/compare"
 echo "$mode $test"
 "$t/compare"
 done
done
