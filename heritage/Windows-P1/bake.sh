#!/bin/bash
set -euo pipefail
mkdir -p build/input/{art/layers,cache}
cp -R upstream/render-engine build/input/
cp -R upstream/source build/input/art/
g++ -O3 -std=c++17 src/bake.cpp -lzstd -o build/bake
cd build/input
bash render-engine/prepare.sh
g++ -std=c++17 -O3 -ffast-math render-engine/scene.cpp -o ../scene
../scene 0 0 450 | ../bake > ../day.partial
mv ../day.partial ../day.jpf
