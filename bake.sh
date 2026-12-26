#!/bin/bash
set -euo pipefail
mkdir -p build/input/{art/layers,cache}
cp -R upstream/render-engine build/input/
cp -R upstream/source build/input/art/
g++ -O3 -std=c++17 src/bake.cpp -lzstd -o build/bake
cd build/input
bash render-engine/prepare.sh
sed -i '1i Mask opacityField(N);' render-engine/silk.h
sed -i '/frame\[index\]=mix(bg,col,alpha\*op);/a\    opacityField[index]=alpha*op;' render-engine/silk.h
g++ -I. -std=c++17 -O3 -ffast-math ../../src/capture.cpp -o ../capture
../capture | ../bake >../solar.partial
mv ../solar.partial ../solar.jpf
