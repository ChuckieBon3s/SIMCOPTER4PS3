#!/bin/bash
set -eu
# Argument is the previous v0.0.4 ddraw_port.c
cd "$(dirname "$0")/.."
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
gcc -O2 -Ips3_platform/source -Ddd8_fill=old_fill -Ddd8_blt=old_blt -Ddd8_rgb=old_rgb -Ddd8_init=old_init -Ddd8_palette=old_palette -c "$1" -o "$t/ref.o"
gcc -O2 -Ips3_platform/source tests/perf.c ps3_platform/source/ddraw_port.c "$t/ref.o" -o "$t/test"
"$t/test"
