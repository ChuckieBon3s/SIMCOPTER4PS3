#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p native-link-check
exec > >(tee native-link-check/build.log) 2>&1
cd build
source env.sh
if [ ! -f full/list ];then
 for f in parts/*.c;do o=$(basename "$f" .c).o; if [ -f full/obj/$o ];then echo full/obj/$o;else echo obj/$o;fi; done >full/list
fi
# Prevent a cached 4:3 object from silently bypassing either projection hook.
for unit in recomp_0001_000 recomp_0006_000; do
 obj=$(grep "/$unit[.]o$" full/list)
 "$ppu-nm" -u "$obj" | grep -E ' U sc_wide$' || { echo "Missing widescreen hook in $obj" >&2; exit 1; }
done
"$ppu-gcc" @full/list full/out/*.o -Wl,-u,__sys_process_param,--gc-sections,-Map,full/test.map -L"$PSL1GHT/ppu/lib" -lrsx -lgcm_sys -lio -lsysutil -laudio -lpthread -lrt -llv2 -lm -o full/test.elf
"$ppu-size" full/test.elf
"$ppu-nm" full/test.elf | grep -E ' [TD] sub_00' >full/linked.txt
test "$(wc -l <full/linked.txt)" = 8062
python3 full/check_link.py

echo OK
