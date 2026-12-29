"""Contact prints from EXE snapshots. No grading. Run with the directory containing art/."""
import csv, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
root=Path(sys.argv[1])
raw=root/'art'
dest=root/'gallery'
dest.mkdir(exist_ok=True)
ink='#172e36'
gold='#edce94'
white='#f3f1e7'
faces={}
def font(n):
    if n not in faces:
        faces[n]=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc',n,index=2)
    return faces[n]
def text(page,x,y,label,size=28,color=white):
    ImageDraw.Draw(page).text((x,y),label,font=font(size),fill=color,anchor='lm')
def title(w,h,name,details):
    p=Image.new('RGB',(w,h),ink)
    text(p,32,46,name,40)
    text(p,34,102,details,23,gold)
    return p
def save(p,name):
    p.save(dest/(name+'.jpg'),quality=95,subsampling=0)
def get(v='new',m=1,t=17.5,w=1920,d=20270621,b='gdi'):
    p=raw/f'{v}-{w}-{m}-{t}-{d}-{b}.raw'
    return Image.frombytes('RGB',(w,w*9//16),p.read_bytes(),'raw','BGRX')
def place(page,photo,x,y,w,h):
    page.paste(photo.resize((w,h),Image.Resampling.LANCZOS),(x,y))
def versions(page):
    for x,label in [(32,'旧版   ·   v0.6.3.2-hotfix'),(844,'新版   ·   v0.6.4-preview')]:
        text(page,x,159,label,26)
caption='上海浦东公开参考点    /    2027.06.21    /    330°    /    GDI    /    模拟天气与示例板书'
def full():
    p=title(1552,1948,'六月之约     /     同一间教室的夏至傍晚',caption+'    /    晴    17 时 30 分')
    for j,v in enumerate(['old','new']):
        y=178+j*891
        text(p,32,y-19,'旧版   ·   v0.6.3.2-hotfix' if j==0 else '新版   ·   v0.6.4-preview',26)
        place(p,get(v,w=3840),32,y+11,1488,837)
    save(p,'before-after')
def details():
    cases=[('01    纸页与铅笔',1,250,1788),('02    星轨笔记本',1,3020,1798),
           ('03    玻璃雨滴与窗纱 · 大雨',4,38,819),('04    黑板航迹与板擦纹理',1,2204,686),
           ('05    机翼与地砖',1,1500,1750),('06    绣球花与粉笔',1,1000,858)]
    p=title(1656,180+len(cases)*403,'局部原像素     /     3840 × 2160','左为旧版，右为新版    /    2027.06.21    17 时 30 分    /    330°    /    GDI    /    模拟晴天，第三组大雨')
    versions(p)
    for j,(name,m,x,y) in enumerate(cases):
        top=180+j*403
        text(p,32,top+28,name,24,gold)
        for k,v in enumerate(['old','new']):
            crop=get(v,m,w=3840).crop((x,y,x+780,y+340))
            p.paste(crop,(32+812*k,top+51))
    p.save(dest/'pixels.png')
    save(p,'details')
def weather():
    p=title(1736,140+3*785,'九种天气    /    同一扇窗与室内光线',caption+'    /    17 时 30 分')
    for j,(mode,name) in enumerate([(1,'晴天'),(2,'多云'),(3,'阴天'),(8,'小雨'),(4,'大雨'),(7,'雷雨'),(6,'大雾'),(5,'降雪'),(9,'雨夹雪')]):
        x=28+564*(j%3);y=136+785*(j//3)
        frame=get(m=mode)
        text(p,x,y+23,'0'+str(j+1)+'    '+name,27)
        place(p,frame.crop((0,216,432,540)),x,y+55,548,411)
        place(p,frame,x,y+470,548,308)
    save(p,'weather')
def sequence():
    p=title(1656,204+8*502,'夏至一日    /    同条件新旧对照',caption+'    /    晴')
    versions(p)
    for j,(t,name) in enumerate([(4.6,'04:36    晨曦'),(9,'09:00    上午'),(12,'12:00    正午'),(15,'15:00    午后'),(17.5,'17:30    斜阳'),(18.7,'18:42    夕照'),(19.45,'19:27    暮色'),(0,'00:00    深夜')]):
        top=180+j*502
        text(p,32,top+28,name,24,gold)
        for k,v in enumerate(['old','new']):
            place(p,get(v,t=t),32+812*k,top+53,780,439)
    save(p,'day')
    p=title(1656,1660,'冬日与初夏    /    下午三点','上海浦东公开参考点    /    2027 年    /    330°    /    GDI    /    模拟晴天与示例板书')
    for k,d in enumerate([20270121,20270621]):
        x=32+812*k
        text(p,x,160,'1 月 21 日' if k==0 else '6 月 21 日')
        im=get(t=15,d=d)
        place(p,im.crop((0,0,500,650)),x,195,780,1014)
        place(p,im,x,1214,780,439)
    save(p,'season')
    p=title(1656,2072,'灯光与窗纱    /    从入夜到午夜',caption+'    /    晴')
    versions(p)
    for j,t in enumerate([20,0]):
        y=205+j*930
        text(p,32,y,'20:00   自动亮灯' if t else '00:00   深夜',24,gold)
        for k,v in enumerate(['old','new']):
            place(p,get(v,t=t).crop((0,54,550,680)),32+812*k,y+28,780,888)
    save(p,'night')
def verify():
    with (dest/'backends.csv').open('w') as f:
        o=csv.writer(f,lineterminator="\n")
        o.writerow(['width','trial','hour','mean_abs_RGB','max_abs_RGB','above_3_percent'])
        for w,m,h in [(1920,1,17.5),(1920,4,17.5),(3840,1,17.5),(3840,4,17.5),(1920,1,20)]:
            a,b=[np.asarray(get(m=m,w=w,t=h,b=b),dtype='int16') for b in ['gdi','gl']]
            d=np.abs(a-b)
            o.writerow([w,m,h,round(float(d.mean()),5),int(d.max()),round(float(100*(d>3).mean()),5)])
            assert d.max()<=3, "backend mismatch in snapshot"
    png=dest/'frames'
    png.mkdir(exist_ok=True)
    for p in sorted(raw.glob('*.raw')):
        w=int(p.stem.split('-')[1])
        frame=Image.frombytes('RGB',(w,w*9//16),p.read_bytes(),'raw','BGRX')
        frame.save(png/(p.stem+'.png'),compress_level=2)
if __name__=='__main__':
    full();details();weather();sequence();verify()
