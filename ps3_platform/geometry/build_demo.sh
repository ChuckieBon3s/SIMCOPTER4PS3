#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
source env.sh
out=${1:-../build-geometry-demo}
mkdir -p "$out/obj" "$out/RSXG00013/USRDIR"
for f in full/backend.c geometry/geometry.c geometry/demo_main.c full/ddraw_port.c vendor/sdl2lite/sdl2lite.c src/portlog.c; do
 "$ppu-gcc" -std=gnu11 -O2 -mcpu=cell -mhard-float -mstrict-align -ffunction-sections -fdata-sections -DSC_GEOMETRY_TEST -DPROBE_PS3 -Iinclude -Ifull -Isrc -Ivendor/sdl2lite -Igeometry -I"$PSL1GHT/ppu/include" -include include/ps3_time.h -c "$f" -o "$out/obj/$(basename "$f" .c).o"
done
"$ppu-gcc" "$out"/obj/*.o -Wl,--gc-sections -L"$PSL1GHT/ppu/lib" -lrsx -lgcm_sys -lio -lsysutil -lsysfs -laudio -lpthread -lrt -llv2 -lm -o "$out/test.elf"
"$ppu-size" "$out/test.elf"
"$ppu-strip" "$out/test.elf" -o "$out/stripped.elf"
sprxlinker "$out/stripped.elf"
cid=UP0001-RSXG00013_00-RSXGEOMETRY00013
make_self_npdrm "$out/stripped.elf" "$out/RSXG00013/USRDIR/EBOOT.BIN" "$cid"
sfo --title="RSX Geometry Test 13" --appid=RSXG00013 -f "$PS3DEV/bin/sfo.xml" "$out/RSXG00013/PARAM.SFO"
pkg --contentid "$cid" "$out/RSXG00013/" "$out/RSX_Geometry_Test_v0.0.13.pkg"
