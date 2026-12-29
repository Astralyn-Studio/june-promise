"""Measure raw EXE screenshots exported losslessly as RGB PNG. No retouching."""
from pathlib import Path
from PIL import Image
import numpy as np
import csv, sys
root = Path(sys.argv[1])
out = csv.writer(sys.stdout,lineterminator='\n')
out.writerow(['hour','old_window_B-R','new_window_B-R','old_sky_Y','new_sky_Y','room_max_difference','backend_MAE','backend_max'])
for h in [18,20,22,0,3,5,12]:
    def im(n):
        return np.array(Image.open(root/f'{n}-{h}.png').convert('RGB'),dtype=np.int16)
    a,b,c=map(im,('old-gdi','run-gdi','run-gl'))
    diff=np.abs(b-c)
    center=np.abs(a[:,450:1700]-b[:,450:1700])
    assert not center.any() and diff.max()<=3
    if h==12: assert np.array_equal(a,b)
    def tint(v):
        return round(np.mean(v[:650,:365,2]-v[:650,:365,0]),2)
    def sky(v):
        return round(float(v[280:350,215:280].mean(axis=(0,1)) @ [.2126,.7152,.0722]),2)
    out.writerow([h,tint(a),tint(b),sky(a),sky(b),center.max(),round(diff.mean(),4),diff.max()])
