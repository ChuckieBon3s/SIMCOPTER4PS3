#!/usr/bin/env bash
# Prepare supported Classics media and regenerate lifted C.
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)

usage() {
    echo "Usage: [OUT=new-dir] [JOBS=4] bash build.sh DISC.iso-or-zip [SimCopter.exe]"
}
die() { echo "$*" >&2; exit 2; }
require_command() { command -v "$1" >/dev/null || die "Missing tool $1. See README.md."; }

if [[ ${1:-} == --help ]]; then usage; exit 0; fi
if (( $# < 1 || $# > 2 )); then usage >&2; exit 2; fi
disc=$(realpath -e "$1")
[[ -f $disc ]] || die "Expected an ISO or ZIP file"
exe=$(dirname "$disc")/SimCopter.exe
if (( $# == 2 )); then exe=$(realpath -e "$2"); fi
out=${OUT:-"$root/build"}
target=lift
export JOBS=${JOBS:-4} PYTHONDONTWRITEBYTECODE=1 PCRECOMP="$root/upstream/pcrecomp"
[[ $JOBS =~ ^[1-9][0-9]*$ ]] || die "JOBS must be positive"
case $target in lift|host|pkg) ;; *) die "Use TARGET=lift, host or pkg";; esac
[[ ! -e $out ]] || die "Output already exists. Choose a fresh directory with OUT=..."

require_command python3
python3 - <<'PY'
from importlib.metadata import version, PackageNotFoundError
import sys
if sys.version_info < (3, 10) or not __debug__:
    sys.exit("Use Python 3.10+ without -O or PYTHONOPTIMIZE")
try:
    if version("capstone") != "5.0.9" or version("pefile") != "2024.8.26":
        sys.exit("Install the pinned versions in requirements.txt")
except PackageNotFoundError:
    sys.exit("Activate your virtual environment and install requirements.txt")
PY
if [[ $target != lift ]]; then
    for cmd in gcc nm ffmpeg ffprobe timeout xargs; do require_command "$cmd"; done
fi
if [[ $target == pkg ]]; then
    source "$root/ps3_platform/env.sh"
    for cmd in "$ppu-gcc" "$ppu-strip" "$ppu-size" "$ppu-nm" pkg sprxlinker make_self_npdrm sfo; do
        require_command "$cmd"
    done
    [[ -f $PS3DEV/bin/sfo.xml && -d $PSL1GHT/ppu/include ]] || die "Check PS3DEV and PSL1GHT"
fi

mkdir -- "$out"
bash "$root/scripts/stage-platform.sh" "$out"
cp -R "$root/upstream/simcopter" "$out/lift"
cd -- "$out"
exec > >(tee build.log) 2>&1
trap 'echo "Failed at line $LINENO. Inspect $PWD/build.log" >&2' ERR
echo "Preparing disc and PE data in $PWD"
mkdir -p lift/game/SIMCOPTER full/pkg/USRDIR
python3 full/extract_cd.py "$disc" "$exe"
exe="$PWD/lift/game/SIMCOPTER/SimCopter.exe"
python3 full/prepare.py "$exe"
python3 full/resources.py "$exe"
echo "Cataloging x86 functions and lifting them to C"
(cd lift && python3 tools/catalog.py && python3 run_lift.py)
python3 "$root/tools/split.py"
python3 "$root/tools/widescreen.py"
echo "Generated C in $PWD/parts"
python3 "$root/patches/apply-scx.py"
