"""Create labeled 1080p stills using the application compositor."""
import csv
import re
import sys
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

lat, lon, directory = sys.argv[1:]
out = Path(directory)
out.mkdir(exist_ok=True,parents=True)
font = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
title = ImageFont.truetype(font, 33,index=2)
label = ImageFont.truetype(font, 22,index=2)
weather = {1:'晴',2:'多云',3:'阴',4:'大雨',6:'雾',8:'小雨'}
def shot(hour, month=6, angle=330, mode=1):
    return (month, hour, angle, mode)

def render(task):
    month, hour, angle, mode = task
    args = [mode,1,hour,20270021+month*100,0,angle,lat,lon]
    r = subprocess.run(['build/proof',*map(str,args)],capture_output=True,check=True)
    count = int(re.search(rb'projected_pixels=(\d+)',r.stderr)[1])
    im = Image.frombytes('RGB',(1920,1080),r.stdout,'raw','BGRX')
    stamp = f'{month:02}21-{int(hour*60):04}-{angle}-{mode}'
    im.save(out/(stamp+'.jpg'),quality=94,subsampling=0)
    return im,count,stamp

series = {
 'bearing':('同一时刻的窗向变化',2,[shot(15,angle=a) for a in (260,330)]+[shot(17.5,angle=a) for a in (260,330)]),
 'season':('一月至六月的光照',4,[shot(h,m) for m in range(1,7) for h in (8,12,17,18.5)]),
 'winter-summer':('冬季与初夏',1,[shot(17,m) for m in (1,6)]),
 'day':('从晨曦到深夜',2,[shot(h) for h in (4.5,8,12,15,18.5,23)]),
 'weather':('同一时刻的天气变化',2,[shot(17.5,mode=m) for m in (1,2,3,8,4,6)]),
}
tasks = list(dict.fromkeys(t for _,_,group in series.values() for t in group))
with ThreadPoolExecutor(max_workers=2) as pool:
    frames = dict(zip(tasks,pool.map(render,tasks)))
with (out/'frames.csv').open('w',newline='') as file:
    writer = csv.writer(file)
    writer.writerow(['file','day','Shanghai hour','bearing','simulated','projected_pixels'])
    for (m,h,a,w),(_,n,stamp) in frames.items():
        writer.writerow([stamp+'.jpg',20270021+100*m,h,a,weather[w],n])
for name,(heading,cols,group) in series.items():
    width = 512 if cols==4 else 800 if cols==2 else 960
    height = width*9//16
    canvas = Image.new('RGB',(cols*(width+6)+42,110+len(group)//cols*(height+50)),'#102b31')
    draw = ImageDraw.Draw(canvas)
    draw.text((24,12),heading,font=title,fill='#fff5da')
    draw.text((24,61),'2027 年   /   上海时间   /   模拟天气   /   无建筑遮挡估算   /   静帧',font=label,fill='#acd4cb')
    for i,task in enumerate(group):
        m,h,a,w = task
        image,count,_ = frames[task]
        x,y = 24+i%cols*(width+6),104+i//cols*(height+50)
        canvas.paste(image.resize((width,height),Image.Resampling.LANCZOS),(x,y))
        desc = f'{m} 月 21 日   {int(h):02}:{int(h%1*60):02}    {a}°   {weather[w]}   ·   '+('有直射' if count else '无直射')
        draw.text((x+5,y+height+6),desc,font=label,fill='#fff5da')
    canvas.save(out/(name+'.jpg'),quality=93,subsampling=0)
