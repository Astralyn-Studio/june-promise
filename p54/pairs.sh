#!/bin/bash
# Same Wine session, alternating old/new then new/old. No other rendering.
set -euo pipefail
mkdir -p pairs
for w in 3840 1920; do
 for n in 1 2;do
  if [[ $n == 1 ]];then order=(old new);else order=(new old);fi
  opts=()
  if [[ $w == 3840 ]];then opts+=(--fullscreen);fi
  for v in "${order[@]}"; do
   (
    cd "$v"
    k="../pairs/$w-$n-$v"
    timeout 65 wine64 JunePromise.exe --offline --size="$w"x"$((w*9/16))" --preview=20270621 --hour=17.5 --weather=1 --gdi --bench=14 --trace "${opts[@]}"
    mv metrics.csv "$k.csv";mv frames.csv "$k.frames";tail -1 "$k.csv"
   )
  done
 done
done
