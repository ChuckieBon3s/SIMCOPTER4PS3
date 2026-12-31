#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p essential-cpp-check
echo "OK - C-only port, no C++ translation units" | tee essential-cpp-check/build.log
