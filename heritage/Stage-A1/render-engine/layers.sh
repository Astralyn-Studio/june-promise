set -eu
mkdir -p art/{clean,daylight,layers,masks} tests checkpoints
export XDG_CACHE_HOME="$PWD/cache"
bash render-engine/prepare.sh
g++ -std=c++17 -O3 -ffast-math render-engine/scene.cpp -o cache/scene
cache/scene
rgba(){ convert -size 1672x941 -depth 8 rgba:cache/"$1".rgba -define png:compression-level=3 "$2/$1.png"; }
for k in interior blank cool-zone; do rgba "$k" art/clean; done
for k in chalk128 chalk127 veil slate branches cumulus; do rgba "$k" art/layers; done
rgba sun-transfer art/daylight
for k in pane direct cloth surface; do convert -size 1672x941 -depth 8 gray:cache/"$k".gray "art/masks/$k.png"; done
for k in 0 60 90 120 143 161 180 225 270 323 370 449 450; do rgba "sample$k" tests; done
