from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
def shot(v='new',w=3840,m=1,h='17.5',r='gdi'):
 data=Path(f'art/{v}-{w}-{m}-{h}-20270621-{r}.raw').read_bytes()
 return Image.frombytes('RGB',(w,w*9//16),data,'raw','BGRX')
def text(im,at,label,size,color='#193831',bold=False):
 font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-'+('Bold' if bold else 'Regular')+'.ttc',size,index=2)
 ImageDraw.Draw(im).text(at,label,font=font,fill=color,anchor='lm')
def board(name,title,note,groups,tw=980,th=552):
 im=Image.new('RGB',(tw*2+108,208+len(groups)*(th+83)),'#f6f5ed')
 text(im,(38,44),'JUNE PROMISE     /     05.5                                     轻 盈 守 候',24,'#347168',True)
 text(im,(36,103),title,45,bold=True);text(im,(38,160),note,24)
 for i,row in enumerate(groups):
  for j,(label,pic) in enumerate(row):
   x,y=36+j*(tw+36),194+i*(th+83)
   text(im,(x,y+25),label,27,'#347168',True)
   im.paste(pic.resize((tw,th),Image.Resampling.LANCZOS),(x,y+58))
 im.save(f'{name}.jpg',quality=95,subsampling=0)
note='2027.06.21    17:30 上海时间    /    330°    /    GDI    /    离线试映，板书为测试样例'
board('compare','同一束光，两个版本',note,[[(label+'   ·   '+kind,shot(v,m=m)) for v,label in [('old','v0.6.4'),('new','v0.6.5')]] for m,kind in [(1,'晴天 4K'),(4,'大雨 4K')]])
board('detail','局部核对    /    原始像素',note,[[(label+'   ·   '+kind,shot(v,m=m).crop((x,y,x+980,y+500))) for v,label in [('old','v0.6.4'),('new','v0.6.5')]] for m,kind,x,y in [(4,'玻璃与水珠',0,375),(1,'板书',1530,565),(1,'桌面与投影',1700,1590)]],980,500)
board('quality','同一教室，四种设置','2027.06.21    17:30 上海时间    /    330°    /    模拟大雨    /    节能档 17:30:36    /    GDI 局部等视野',[[('1080P   ·   高品质',shot(w=1920,m=4).crop((0,120,490,420))),('2K   ·   高品质',shot(w=2560,m=4).crop((0,160,653,560)))],[('4K   ·   高品质',shot(m=4).crop((0,240,980,840))),('1080P   ·   低动效',shot(w=1920,m=4,h='17.51').crop((0,120,490,420)))]],980,600)
board('adaptive','画质随负载变化','受控测试程序    /    每帧注入 10 份模拟耗时，读数仅用于演示    /    2027.06.21  17:30  模拟晴天', [[(title,Image.open('art/'+n+'.jpg').crop((320,117,2240,1327))) for n,title in row] for row in [[('original','01    自动 · 2K 高品质'),('reduced','02    持续过载 · 1080P 低动效')],[('restored','03    负载下降 · 回到 2K 低动效'),('locked','04    手动锁定 · 1080P 高品质')]]],980,618)
