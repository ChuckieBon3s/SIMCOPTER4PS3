#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=full/pkg/USRDIR/game/SIMCOPTER/SMK
for m in INTRO1 INTRO2 MENUSKY HRGLASS; do
 python3 full/prepare_movies.py "$d/$m.SMK" "$d"
done
