#!/bin/bash
# Run after building the host harness with the prepared data at full/pkg/USRDIR.
set -euo pipefail
cd "$(dirname "$0")/../build"
test -f full/pkg/USRDIR/INIT.DAT
mkdir -p full/hostlogs
full/host_all --controls
SC_FAST_MOVIES=1 timeout 120 full/host_all --menu
test -s full/hostlogs/menu.ppm && test -s full/hostlogs/menu-down.ppm
if cmp -s full/hostlogs/menu.ppm full/hostlogs/menu-down.ppm; then
 echo "Selection frames are identical" >&2
 exit 1
fi
echo 'OK - host menu input'
