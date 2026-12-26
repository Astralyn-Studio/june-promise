set -eu
Xvfb :112 -screen 0 3840x2160x24 -nolisten tcp > build/x112.log 2>&1 &
xp=$!
trap 'kill $xp' EXIT
export DISPLAY=:112
sleep 1
wineserver64 -w
bash tests/bench.sh winter4k --fullscreen --gdi --preview=20270101 --hour=8 --bench=12
bash tests/bench.sh live4k --fullscreen --bench=12
wineserver64 -w
