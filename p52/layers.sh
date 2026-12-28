#!/bin/bash
# After "bash build.sh". No external art files are needed.
set -euo pipefail
g++ -std=c++17 -O3 -pthread p52/planes.cpp -lzstd -o build/planes
build/planes
cp p52/{veil.svg,touch.svg,ASSETS.md} build/master
python3 - <<'PY'
from PIL import Image
from pathlib import Path
root=Path('build/master')
for ext in ['*.pgm','*.ppm']:
    for f in root.glob(ext):
        Image.open(f).save(f.with_suffix('.png'))
im=Image.open(root/'classroom.png')
for w in (1920,2560):
    im.resize((w,w*9//16),Image.Resampling.LANCZOS).save(root/f'classroom-{w}.png')
PY
