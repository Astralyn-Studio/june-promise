#!/bin/bash
set -eu
mkdir -p build
if [[ ${1:-} == --reuse-asset ]]; then test -s build/pudong.bin; else node pudong/pack.cjs; fi
g++ -O3 -pthread -std=c++17 pudong/check.cpp -lzstd -o build/check-weather
build/check-weather
g++ -O3 -pthread -std=c++17 pudong/proof.cpp -lzstd -o build/proof
