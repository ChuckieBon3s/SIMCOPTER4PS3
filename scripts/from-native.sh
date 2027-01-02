#!/bin/bash
set -euo pipefail
[[ $# == 3 ]] || { echo 'Usage: bash scripts/from-native.sh gen lift_stats.json SimCopter.exe'; exit 2; }
gen=$(realpath -e "$1")
stats=$(realpath -e "$2")
exe=$(realpath -e "$3")
cd "$(dirname "$0")/.."
mkdir build || { echo 'Choose an empty checkout. Preserve your previous build separately.'; exit 1; }
bash scripts/stage-platform.sh
(
 cd build
 mkdir -p lift/src/recomp lift/work full/pkg/USRDIR
 ln -s "$gen" lift/src/recomp/gen
 cp "$stats" lift/work/lift_stats.json
 python3 ../tools/split.py
 python3 ../tools/widescreen.py
 python3 full/prepare.py "$exe"
 python3 full/resources.py "$exe"
 bash full/ppu_units.sh
)
bash scripts/check-real-ps3-services.sh
bash scripts/check-real-native-link.sh
bash scripts/package-real-native.sh
