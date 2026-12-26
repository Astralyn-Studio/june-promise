set -euo pipefail
g++ -O3 -ffast-math -std=c++17 src/proof.cpp -lzstd -o build/proof
for arg in 20270101-08 20270101-11 20270101-12 20270101-16.5 20270101-17.25 20270101-18.5 20270621-04.3 20270621-05 20270621-12 20270621-19 20270621-23;do
 build/proof ${arg%-*} ${arg#*-} 0 1 |convert -size 1672x941 -depth 8 bgra:- -alpha off -quality 97 preview/$arg.jpg
done
montage preview/2027*.jpg -tile 2x -geometry 552x310+2+2 -background '#e3e5e4' build/all.jpg
