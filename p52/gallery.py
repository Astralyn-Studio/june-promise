"""P5.1 and P5.2 use matching proof binaries with their own assets."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
from concurrent.futures import ThreadPoolExecutor
import subprocess,sys,csv,re
old,root=map(Path,sys.argv[1:])
root.mkdir(parents=True,exist_ok=True)
raw=root/'png'
raw.mkdir(exist_ok=True)
forms={1:'晴天',2:'多云',3:'阴天',4:'大雨',8:'小雨',5:'降雪',6:'雾',7:'雷雨强风',10:'雨后放晴'}
times=[(6,t,1) for t in (4.5,8,12,15.5,17.5,19.3,21)]
weather=[(6,17.5,w) for w in [1,2,3,8,4,10,6,7]]+[(1,16,5)]
seasons=[(m,16,1) for m in range(1,7)]
test=[(6,17.5,w) for w in [1,4,6]]+[(6,21,1)]
def target(v,task,l):
 m,t,w=task
 hm=round(t*60)
 return raw/f'{v}-2027{m:02}21-{hm//60:02}{hm%60:02}-{w}-{[1080,1440,2160][l]}p.png'
def render(job):
 v,task,l=job
 m,t,w=task
 f=target(v,task,l)
 wd=old if v=='P51' else Path.cwd()
 exe='./proof' if v=='P51' else 'build/proof'
 shot=subprocess.run([exe,*map(str,[w,1,t,20270021+m*100,l,330])],cwd=wd,capture_output=True,check=True)
 width=(1920,2560,3840)[l]
 img=Image.frombytes('RGB',(width,width*9//16),shot.stdout,'raw','BGRX')
 img.save(f,compress_level=2)
 print(f.name,shot.stderr.decode().strip(),flush=True)
 return [f.name,forms[w],330,'Pudong public WGS84','Shanghai',re.search(rb'projected_pixels=(\d+)',shot.stderr)[1].decode()]
jobs=[(v,t,2) for v in ['P51','P52'] for t in test]+[('P52',t,0) for t in dict.fromkeys(times+weather+seasons)]+[('P52',t,1) for t in test[:2]]
with ThreadPoolExecutor(2) as pool, (root/'inputs.csv').open('w',encoding='utf-8-sig') as report:
 writer=csv.writer(report);writer.writerow(['File','Simulation','Azimuth','Position','Time zone','Projection candidates'])
 writer.writerows(pool.map(render,jobs))
def font(size,serif=False):
 return ImageFont.truetype('/usr/share/fonts/opentype/noto/Noto'+('Serif' if serif else 'Sans')+'CJK-Regular.ttc',size,index=2)
paper='#f6f3eb';ink='#143e3a';olive='#4b6960';copper='#985337'
def sheet(stem,title,items,cols,sub,w=864,h=486,exact=False):
 step=h+74
 page=Image.new('RGB',(cols*(w+22)+34,158+step*((len(items)+cols-1)//cols)),paper)
 draw=ImageDraw.Draw(page)
 draw.text((27,13),title,font=font(45,True),fill=ink)
 draw.text((29,86),sub,font=font(23),fill=olive)
 for i,(label,f,box) in enumerate(items):
  x=28+(i%cols)*(w+22);y=139+i//cols*step
  im=Image.open(f)
  if box:im=im.crop(box)
  if exact:assert im.size==(w,h)
  else:im=im.resize((w,h),Image.Resampling.LANCZOS)
  page.paste(im,(x,y))
  draw.text((x+2,y+h+8),f'{i+1:02d}',font=font(22),fill=copper)
  draw.text((x+54,y+h+6),label,font=font(25),fill=ink)
 page.save(root/(stem+('.png' if exact else '.jpg')),quality=95,subsampling=0)
def caption(task):
 m,t,w=task
 hm=round(t*60)
 return f'{m:02} 月 21 日    {hm//60:02}:{hm%60:02}    {forms[w]}'
sub='2027 年   /   上海时间   /   浦东代表点   /   330°   /   模拟天气 · 单帧'
for stem,title,tasks in [('day','同一间教室的一天',times),('weather','窗外的天气',weather),('seasons','从寒假到初夏',seasons)]:
 sheet(stem,title,[(caption(t),target('P52',t,0),None) for t in tasks],1,sub,1024,576)
compare=[('v0.6.'+str(i+1)+'     '+caption(t),target(v,t,2),None) for t in test for i,v in enumerate(('P51','P52'))]
sheet('compare','光落窗前     /     同条件对照',compare,2,sub+'   /   4K 合成缩览')
sheet('phone','光落窗前     /     夕照',compare[:2],1,sub,1024,576)
crops=[('左窗与纱帘',0,0,588),('玻璃雨滴',1,0,275),('窗框与树影',0,1120,678),('地面',0,1536,1700),('桌面受光',0,113,1350),('木纹与纸页',0,380,1736),('灯下黑板',3,1040,436)]
details=[]
for label,k,x,y in crops:
 t=test[k]
 for i,v in enumerate(['P51','P52']):
  details.append(('v0.6.'+str(i+1)+'    '+label+'   '+caption(t),target(v,t,2),(x,y,x+656,y+390)))
sheet('detail','原始像素     /     4K 局部',details,2,sub+'   /   每格 656 × 390',656,390,True)
