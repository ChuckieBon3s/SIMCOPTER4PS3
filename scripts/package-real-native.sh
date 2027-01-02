#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source ps3_platform/env.sh
mkdir -p package-check build-real-native-pkg/pkg/USRDIR
exec > >(tee package-check/build.log) 2>&1
dst=build-real-native-pkg
cid=UP0001-SCPJ00410_00-SIMCOPTERPJ00410
"$ppu-strip" build/full/test.elf -o "$dst/core.elf"
sprxlinker "$dst/core.elf"
make_self_npdrm "$dst/core.elf" "$dst/pkg/USRDIR/EBOOT.BIN" "$cid"
sfo --title="SimCopter PS3 v0.1.0-alpha.4j (Alpha 4 Juliet)" --appid=SCPJ00410 -f "$PS3DEV/bin/sfo.xml" "$dst/pkg/PARAM.SFO"
cp "${SC_ICON:-$PS3DEV/bin/ICON0.PNG}" "$dst/pkg/ICON0.PNG"
test "$(find "$dst/pkg" -type f | wc -l)" = 3
python3 scripts/check-juliet.py "$dst/core.elf" "$dst/pkg" "$cid"
pkg --contentid "$cid" "$dst/pkg/" "$dst/base.pkg"
python3 scripts/check-juliet.py "$dst/core.elf" "$dst/pkg" "$cid" "$dst/base.pkg"
cp "$dst/base.pkg" JULIET.pkg
package_finalize JULIET.pkg
python3 scripts/check-juliet.py "$dst/core.elf" "$dst/pkg" "$cid" "$dst/base.pkg" JULIET.pkg
sha256sum JULIET.pkg
