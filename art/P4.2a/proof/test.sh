#!/bin/bash
set -eu
p3=$1
jpf=${2:-"$p3/assets/prebuilt/solar.jpf"}
host=$(bash proof/build.sh "$p3")
node proof/render.cjs "$host" "$p3" "$jpf"
node proof/compare.cjs
