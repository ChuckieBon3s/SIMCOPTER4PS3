#!/bin/bash
# Use after building the desktop harness with the prepared data.
set -euo pipefail
cd "$(dirname "$0")/../build"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for width in 848 640; do
 unset SC_TOGGLE_WIDE
 if [[ $width == 640 ]]; then export SC_TOGGLE_WIDE=1; fi
 SC_FAST_MOVIES=1 SC_TRY_GAME=enter SC_CONFIRM=1 SC_WAIT_WORLD=1 timeout 120 full/host_all full/pkg/USRDIR/INIT.DAT >"$tmp/$width.log"
 grep -q 'stop=GAME PROBE' "$tmp/$width.log"
 grep -q "city projection ${width}x480" full/hostlogs/runtime.log
 for f in air rotor board; do
  test "$(sed -n '2p;2q' full/hostlogs/$f.ppm)" = "$width 480"
 done
 cp full/hostlogs/career.ppm "$tmp/$width.ppm"
done
cmp "$tmp/640.ppm" "$tmp/848.ppm"
echo 'PASS standard and wide city views with matching career screens'
