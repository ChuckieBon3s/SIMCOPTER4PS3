#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
gcc -std=gnu11 -pthread -Iupstream_compat/include tests/juliet_trace.c ps3_platform/src/portlog.c -o "$tmp/trace"
(cd "$tmp" && ./trace)
gcc -std=gnu11 -pthread -Iupstream_compat/include tests/juliet_targets.c ps3_platform/src/portlog.c -o "$tmp/targets"
(cd "$tmp" && ./targets)
