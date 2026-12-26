#!/bin/bash
set -euo pipefail
mkdir -p build
for name in core scaler environment; do
  g++ -std=c++17 -O3 tests/$name.cpp -o build/$name -lzstd -pthread
done
node tests/reference.js | build/core
build/scaler
build/environment
