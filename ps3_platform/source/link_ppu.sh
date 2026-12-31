#!/bin/bash
set -eu
source env.sh
mkdir -p full/out
for f in full/runtime.c full/movie.c full/ddraw_port.c full/ddraw_present.c src/portlog.c full/screen.c full/backend.c vendor/sdl2lite/sdl2lite.c;do
 opt=-Os; case "$f" in full/runtime.c|full/ddraw_port.c|full/backend.c|full/ddraw_present.c) opt=-O2;; esac
 "$ppu-gcc" "${flags[@]}" "$opt" -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize -Iparts -Isrc -Ivendor/sdl2lite -include include/ps3_time.h -c "$f" -o full/out/$(basename "$f" .c).o
done
if [ ! -f full/list ];then
 for f in parts/*.c;do o=$(basename "$f" .c).o; if [ -f full/obj/$o ];then echo full/obj/$o;else echo obj/$o;fi; done >full/list
fi
"$ppu-gcc" full/out/*.o @full/list -Wl,--gc-sections,-Map,full/test.map -L"$PSL1GHT/ppu/lib" -lrsx -lgcm_sys -lio -lsysutil -lsysfs -laudio -lpthread -lrt -llv2 -lm -o full/test.elf
"$ppu-size" full/test.elf
"$ppu-nm" full/test.elf | grep -E ' [TD] sub_00' >full/linked.txt
test "$(wc -l <full/linked.txt)" = 8062
python3 full/check_link.py
