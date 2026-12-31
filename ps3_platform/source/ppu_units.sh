#!/bin/bash
# Run from the source root. The list pins the optimization level of each unit.
set -eu
source env.sh
mkdir -p full/patched obj full/obj full/pkg/USRDIR
if [ "$#" = 1 ]; then
 o="$1"; opts=()
 case "$o" in obj/recomp_0019_00[356].o) opts=(-O2 -DSC_HOT -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize);; full/patched/*) opts=(-fwrapv);; full/obj/*) opts=(-Os -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize);; esac
 "$ppu-gcc" "${flags[@]}" "${opts[@]}" -c "parts/$(basename "$o" .o).c" -o "$o"
 exit
fi
xargs -n1 -P"${JOBS:-4}" bash full/ppu_units.sh <full/list
