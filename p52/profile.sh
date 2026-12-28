#!/bin/bash
# Profile the production renderer at a given commit, excluding I/O and Windows presentation.
set -euo pipefail
work=$(mktemp -d)
git archive "$1" src upstream/render-engine/wind.h pudong/proof.cpp | tar -x -C "$work"
mkdir "$work/build"
ln -s "$(realpath "$2")" "$work/build/pudong.bin"
cd "$work"
sed -i '1i #include <chrono>\nusing Clock=std::chrono::steady_clock; double cost[5]{}; Clock::time_point tick; void mark(int n){auto t=Clock::now();if(n>=0)cost[n]+=std::chrono::duration<double,std::milli>(t-tick).count();tick=t;}' pudong/proof.cpp
sed -i '/auto s=stage.frame/i\  mark(-1);
 /finish.compose/a\  mark(4);
 /fprintf(stderr/i\ for(double d:cost)fprintf(stderr,"%.3f ",d/count);
' pudong/proof.cpp
sed -i '/pane.draw/i\  mark(0);
 /hands(out/a\  mark(1);
' src/pudong.hpp
sed -i '/  canopy(stage/i\  mark(2);
 /  cloth(film/a\  mark(3);
' src/finish.hpp
g++ -O3 -pthread -std=c++17 pudong/proof.cpp -lzstd -o proof
echo 'ms/frame: room glazing upscale/restore canopy/cloth chalk'
for preset in 4 1;do BENCH=1 ./proof "$preset" 90 17.5 20270621 2 330;done
