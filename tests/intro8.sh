#!/usr/bin/env bash
# Run from the build directory. Optional SC_INTRO_RAW captures 720p BGR0 on x86.
set -euo pipefail
unset SC_FAST_MOVIES
SC_CHECK_INTRO=1 timeout 150 full/host_all --menu
log=full/hostlogs/runtime.log
grep -F 'intro=1 decoded=202 presented=202 hidden=0' "$log"
grep -F 'intro=2 decoded=838 presented=636 hidden=202' "$log"
for f in intro1-100 intro2-230 intro2-700; do test -s "full/hostlogs/$f.ppm";done
