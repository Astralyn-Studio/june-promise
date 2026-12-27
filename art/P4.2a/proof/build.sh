#!/bin/bash
set -eu
src="$1/src"
tmp=$(mktemp -d)
# Linux-only host, substitute the packed atlas binding without touching P3.
sed -e '/include <windowsx.h>/d' -e '/extern "C" const uint8_t ui_pack/d' "$src/glass.hpp" > "$tmp/hostglass.hpp"
g++ -O2 -std=c++17 -I"$tmp" -I"$src" proof/host.cpp -lzstd -o "$tmp/artproof"
echo "$tmp/artproof"
