#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ $# -lt 1 ]]; then echo 'Usage: bash build.sh DISC.iso [SimCopter.exe]';exit 2;fi
bash scripts/check-real-core-c.sh "$@"
bash scripts/check-real-essential-cpp.sh
bash scripts/check-real-ps3-services.sh
bash scripts/check-real-native-link.sh
bash scripts/package-real-native.sh
if [[ ! -e SC_DATA ]]; then python3 prepare-assets.py "$@"; else echo "Keeping existing SC_DATA";fi
