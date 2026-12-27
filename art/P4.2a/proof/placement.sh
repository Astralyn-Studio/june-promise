#!/bin/bash
set -eu
tmp=$(mktemp -d)
g++ -O2 -I"$1/src" proof/placement.cpp -lzstd -o "$tmp/place"
for tag in clear cloud rain dusk night neutral;do
echo "$tag"
node -e 'require("sharp")(process.argv[1]).resize(1672,941,{fit:"fill"}).ensureAlpha().raw().toBuffer().then(a=>{for(let i=0;i<a.length;i+=4){const r=a[i];a[i]=a[i+2];a[i+2]=r}process.stdout.write(a)})' "plates/$tag.png" | "$tmp/place" "$2"
done
