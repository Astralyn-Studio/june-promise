#!/bin/bash
# From the evidence root, trace/ and fixed/ hold the respective Windows builds.
# Same public test profile as bench.sh. Do not run other rendering jobs in parallel.
set -euo pipefail
wineserver64 -p240 || true
for i in 1 2 3;do
  order=(trace fixed)
  if [[ $i == 2 ]];then order=(fixed trace);fi
  for rev in "${order[@]}";do
    (
      cd "$rev"
      key=3840-1-pair$i
      timeout 55 wine64 JunePromise.exe --size=3840x2160 --fullscreen --offline --bench=8 --trace --preview=20270621 --hour=17.5 --weather=1 --gdi
      mv metrics.csv "$key.csv"
      mv frames.csv "$key.frames"
      echo "$i $rev $(tail -1 "$key.csv")"
    )
  done
done
