set -eu
mkdir -p cache
for f in art/source/*.png; do
 convert "$f" -depth 8 rgb:cache/$(basename "$f" .png).rgb
done
node render-engine/letter.js
convert -size 1536x1536 -depth 8 rgba:cache/type.rgba art/layers/chalk.png
node -e 'const {layout}=require("./render-engine/layout");for(let n of [128,127,0,36])require("fs").writeFileSync("cache/"+n+".txt",layout(n).map(row=>row.join(" ")).join("\n"))'
