#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source ps3_platform/env.sh
mkdir -p package-check build-real-native-pkg/pkg/USRDIR
exec > >(tee package-check/build.log) 2>&1
dst=build-real-native-pkg
cid=UP0001-SCPC00403_00-SIMCOPTERPC00403
"$ppu-strip" build/full/test.elf -o "$dst/core.elf"
sprxlinker "$dst/core.elf"
make_self_npdrm "$dst/core.elf" "$dst/pkg/USRDIR/EBOOT.BIN" "$cid"
sfo --title="SimCopter PS3 v0.1.0-alpha.4c (Alpha 4 Charlie)" --appid=SCPC00403 -f "$PS3DEV/bin/sfo.xml" "$dst/pkg/PARAM.SFO"
cp "${SC_ICON:-$PS3DEV/bin/ICON0.PNG}" "$dst/pkg/ICON0.PNG"
test "$(find "$dst/pkg" -type f |wc -l)" = 3
pkg --contentid "$cid" "$dst/pkg/" SimCopter-PS3-v0.1.0-alpha.4c.pkg
pkg -l SimCopter-PS3-v0.1.0-alpha.4c.pkg >package-check/contents.txt
sha256sum SimCopter-PS3-v0.1.0-alpha.4c.pkg
echo OK
