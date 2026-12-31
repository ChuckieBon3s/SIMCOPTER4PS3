#!/usr/bin/env bash
set -euo pipefail
# ELFv1 exports a function descriptor in the data section.
 source env.sh
 mkdir -p ppu-check
 for f in full/runtime.c full/backend.c; do
  "$ppu-gcc" "${flags[@]}" -Os -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize -Iparts -Isrc -Ivendor/sdl2lite -include include/ps3_time.h -c "$f" -o "ppu-check/$(basename "$f" .c).o"
 done
 "$ppu-nm" ppu-check/runtime.o | grep -E ' [DT] sc_pcm_mix$' >ppu-check/mixer.txt
 "$ppu-nm" ppu-check/backend.o | grep ' U sc_pcm_mix$' >>ppu-check/mixer.txt
 echo "PASS PPU runtime and backend objects"
