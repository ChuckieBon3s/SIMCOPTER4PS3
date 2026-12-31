#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source ps3_platform/env.sh
mkdir -p package-check build-real-native-pkg/pkg/USRDIR
exec > >(tee package-check/build.log) 2>&1
dst=build-real-native-pkg
cid=UP0001-SCPC00004_00-SIMCOPTERPC00004
"$ppu-strip" build/full/test.elf -o "$dst/core.elf"
sprxlinker "$dst/core.elf"
make_self_npdrm "$dst/core.elf" "$dst/pkg/USRDIR/EBOOT.BIN" "$cid"
sfo --title="SimCopter PS3 v0.1.0-alpha.4b (Alpha 4 Bravo)" --appid=SCPC00004 -f "$PS3DEV/bin/sfo.xml" "$dst/pkg/PARAM.SFO"
count=2
if [[ -n ${SC_ICON:-} ]]; then
 cp "$SC_ICON" "$dst/pkg/ICON0.PNG"
 count=3
fi
test "$(find "$dst/pkg" -type f |wc -l)" = "$count"
pkg --contentid "$cid" "$dst/pkg/" SimCopter-PS3-v0.1.0-alpha.4b.pkg
pkg -l SimCopter-PS3-v0.1.0-alpha.4b.pkg >package-check/contents.txt
sha256sum SimCopter-PS3-v0.1.0-alpha.4b.pkg
echo OK
