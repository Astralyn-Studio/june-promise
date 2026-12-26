set -euo pipefail
mkdir -p build/single
cp history/r3/*.hpp build/single/
cp src/proof.cpp build/single/
# lighting includes ../upstream relative to its source
g++ -Isrc -O3 -ffast-math -std=c++17 build/single/proof.cpp -lzstd -o build/single/proof
g++ -O3 -ffast-math -std=c++17 src/proof.cpp -lzstd -pthread -o build/parallel
for entry in "20270101 0 24 90" "20270621 0 24 90" "20270321 7 8 10 1 90" "20270420 17 20 10 2 270";do
 for prog in single/proof parallel;do
  build/$prog $entry 2>build/err |sha256sum >build/$prog.hash
 done
 cmp build/single/proof.hash build/parallel.hash
 echo "$entry $(cat build/parallel.hash)"
done
