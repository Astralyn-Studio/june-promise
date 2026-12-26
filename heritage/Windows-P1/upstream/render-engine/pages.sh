set -eu
export XDG_CACHE_HOME="$PWD/cache"
cp releases/empty.mp4 mobile-preview/base.mp4
cp art/layers/chalk.png mobile-preview/chalk.png
cp releases/June-Promise-*.mp4 mobile-preview/
cp releases/Day-change.mp4 mobile-preview/
convert art/source/clean-study-02.png -quality 94 mobile-preview/clean.jpg
convert tests/sample0.png -quality 96 mobile-preview/still.jpg
cp releases/Compare.mp4 mobile-preview/
convert tests/sample143.png -quality 96 mobile-preview/still.jpg
convert tests/sample{0,60,143,161,225,323}.png -crop 432x608+0+0 +repage -background '#f5f4ef' -splice 4x0 +append -crop 1308x608 +repage -splice 0x4 -append -quality 97 releases/Breeze.jpg
node render-engine/pages.js
