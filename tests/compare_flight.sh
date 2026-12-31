#!/usr/bin/env bash
# Compare complete host builds with the same extracted game data.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
old=$(realpath "$1")
new=$(realpath "$2")
temp=$(mktemp -d)
echo "Isolated logs in $temp"
for version in old new; do
 mkdir -p "$temp/$version/full"
 ln -s "${!version}/full/host_all" "$temp/$version/full/host_all"
 ln -s "$new/game-test" "$temp/$version/game-test"
done
for version in old new old new; do
 (cd "$temp/$version" && bash "$root/tools/test-career.sh")
done
