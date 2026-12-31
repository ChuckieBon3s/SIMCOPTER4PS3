#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p ps3-services-check
exec > >(tee ps3-services-check/build.log) 2>&1
bash scripts/stage-platform.sh
cd build
set -eu
source env.sh
mkdir -p full/out
for f in full/runtime.c full/movie.c full/ddraw_port.c full/ddraw_present.c src/portlog.c full/screen.c full/backend.c vendor/sdl2lite/sdl2lite.c;do
 opt=-Os; case "$f" in full/runtime.c|full/ddraw_port.c|full/backend.c|full/ddraw_present.c) opt=-O2;; esac
 "$ppu-gcc" "${flags[@]}" "$opt" -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize -Iparts -Isrc -Ivendor/sdl2lite -include include/ps3_time.h -c "$f" -o full/out/$(basename "$f" .c).o
done

echo OK
