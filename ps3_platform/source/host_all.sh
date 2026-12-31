#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p full/hostobj
flags=(-O0 -fwrapv -fno-strict-aliasing -std=gnu11 -DHOST_TEST -DRECOMP_LOCAL_REGS -DRECOMP_RETADDR=0u -DHLE_BOUNDED_MEMORY -DRECOMP_TRACE -Iinclude -Iparts)
if [[ ${1:-} == --unit ]]; then
 f=$2; o=full/hostobj/$(basename "$f" .c).o
 if [[ $f == full/ddraw_port.c ]]; then flags+=(-O2); fi
 case "$f" in parts/recomp_0019_00[356].c) flags+=(-O2 -DSC_HOT -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize);; full/runtime.c) flags+=(-O2);; esac
 gcc "${flags[@]}" -w -c "$f" -o "$o.tmp"; mv "$o.tmp" "$o"; exit
fi
printf '%s\n' parts/recomp_*.c | xargs -P "${JOBS:-3}" -n1 bash full/host_all.sh --unit
for f in full/runtime.c full/movie.c full/ddraw_port.c src/portlog.c; do bash full/host_all.sh --unit "$f"; done
objects=()
for f in parts/recomp_*.c full/runtime.c full/movie.c full/ddraw_port.c src/portlog.c; do
 objects+=("full/hostobj/$(basename "$f" .c).o")
done
gcc "${objects[@]}" -pthread -lm -ldl -o full/host_all
nm full/host_all | grep ' T sub_00' > full/host_all_symbols.txt
python3 full/verify.py
full/host_all --messages
full/host_all --controls
for test in gdi wsprintf graphics-dispatch version-dispatch find smack; do full/host_all --"$test"; done
timeout 120 full/host_all --menu
