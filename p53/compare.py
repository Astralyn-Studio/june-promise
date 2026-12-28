"""From the evidence root, compare fixed-step BGRA outputs and make proof sheets."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import csv
import numpy as np
src=Path('art')
dest=Path('frames')
dest.mkdir(exist_ok=True)
font='/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
def text(sheet,xy,s,px=21,color='#f3f1de'):
    ImageDraw.Draw(sheet).text(xy,s,font=ImageFont.truetype(font,px,index=2),fill=color)
def get(name,w,rev):
    a=np.fromfile(src/f'{name}-{w}-{rev}.raw',dtype=np.uint8).reshape(w*9//16,w,4)
    return a[:,:,2::-1]
def diff(a,b,writer,what,w,rev):
    d=np.abs(a.astype('i2')-b)
    c=np.bincount(d.ravel(),minlength=256).cumsum()
    row=[what,w,rev,round(float(d.mean()),6),int(c.searchsorted(.99*d.size)),d.max(),round(100*(d>8).mean(),6)]
    writer.writerow(row)
    print(*row,flush=True)
scenes={'sun':'夕照   06.21   17:30','grey':'阴天   06.21   17:30','rain':'大雨   06.21   17:30','snow':'降雪   01.21   16:00','night':'夜间   06.21   21:00'}
cols={'old':'0.6.2   /   原合成','gdi':'0.6.3   /   GDI','gl':'0.6.3   /   OpenGL · 软件设备'}
sheet=Image.new('RGB',(3*480+4*14,1740),'#10282c')
text(sheet,(16,11),'六月之约     /     同一帧的三条渲染路径',34)
text(sheet,(16,67),'2027 年 上海时间   ·   330°   ·   模拟天气   ·   固定步长   ·   粉笔字为 50 天排版测试   ·   1080p 等比缩图',22,'#acd1c4')
for j,k in enumerate(cols):text(sheet,(14+494*j,116),cols[k],23,'#f4cd80')
crops=Image.new('RGB',(3*480+4*14,1530),'#10282c')
text(crops,(16,11),'局部放大检查     /     3840 × 2160 合成原像素',34)
text(crops,(16,68),'2027.06.21   17:30   ·   330°   ·   晴天试映，末行为大雨   ·   50 天为排版示例   ·   每格 480 × 224，未缩放',22,'#acd1c4')
for j,k in enumerate(cols):text(crops,(14+494*j,116),cols[k],23,'#f4cd80')
with open('pixels.csv','w') as out:
    writer=csv.writer(out,lineterminator='\n')
    writer.writerow(['scene','width','comparison','MAE_255','p99','max','channels_over_8_pct'])
    for w in [1920,2560,3840]:
        for i,name in enumerate(scenes):
            if w>1920 and name not in ('sun','rain'):continue
            a=get(name,w,'old')
            for j,k in enumerate(cols):
                b=a if not j else get(name,w,k)
                im=Image.fromarray(b)
                if j:diff(a,b,writer,name,w,k+'-old')
                im.save(dest/f'{name}-{w}-{k}.png',compress_level=2)
                if w==1920:
                    y=162+314*i
                    text(sheet,(14,y-5),scenes[name],19)
                    sheet.paste(im.resize((480,270),Image.Resampling.LANCZOS),(14+j*494,y+26))
                if w==3840:
                    for row,(label,x,y) in enumerate([('窗框投影',1540,1540),('桌面反光',50,1580),('粉笔笔触',1700,774),('窗纱边缘',176,680),('玻璃水滴',168,865)]):
                        if (name=='rain')!=(row==4):continue
                        yy=164+270*row
                        text(crops,(14,yy-5),label,19)
                        crops.paste(im.crop((x,y,x+480,y+224)),(14+j*494,yy+26))
    for backend in ['test-init','test-fallback']:
        diff(get('sun',1920,'gdi'),get('sun',1920,backend),writer,'sun',1920,backend+'-gdi')
    for m in [2,6,7,8,9]:
        diff(get('w'+str(m),1920,'gdi'),get('w'+str(m),1920,'gl'),writer,'weather'+str(m),1920,'gl-gdi')
sheet.save('comparison.jpg',quality=94,subsampling=0)
crops.save('crops.png')
