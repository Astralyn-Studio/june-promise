#!/bin/bash
set -eu
mkdir -p build
node pudong/pack.cjs
g++ -O3 -pthread -std=c++17 pudong/check.cpp -lzstd -o build/check-weather
build/check-weather
g++ -O3 -pthread -std=c++17 pudong/proof.cpp -lzstd -o build/proof
