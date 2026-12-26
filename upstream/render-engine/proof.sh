set -euo pipefail
cache/scene 0 143 144 | convert -size 1672x941 -depth 8 rgb:- -filter Lanczos -resize 3840x2160! -depth 8 rgb:cache/uhd.rgb
node render-engine/proof.js
convert -size 3840x2160 -depth 8 rgb:cache/uhd-type.rgb -define png:compression-level=4 releases/UHD-proof.png
