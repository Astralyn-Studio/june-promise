"""Drive the release binary on a dedicated 1920 x 1080 test display."""
from subprocess import run
from time import monotonic,sleep
from math import pi,cos,sin
start=monotonic()
def event(label):print(f'{monotonic()-start:5.2f}  {label}',flush=True)
def cmd(*items):run(['xdotool',*map(str,items)],check=True)
x,y=1297,660
def motion(path,seconds):
 global x,y
 keys=[]
 count=len(path)
 for a,b in path:
  x,y=a,b
  keys+=['mousemove',round(a*4/3),round(b*4/3),'sleep',f'{seconds/count:.5f}']
 cmd(*keys)
def move(a,b,d=.30):
 n=max(3,round(d*55))
 f=[.5-.5*cos(i*pi/n) for i in range(1,n+1)]
 motion([(x+(a-x)*q,y+(b-y)*q) for q in f],d)
def click(a,b,delay=.85):
 move(a,b);sleep(.10);cmd('click',1);sleep(delay)
def key(s,d=.85):cmd('key',s);sleep(d)
def drag(a,b,c,d,span=1.4):
 move(a,b);sleep(.15);cmd('mousedown',1);move(c,d,span);cmd('mouseup',1);sleep(.48)
event('教室 / 上午');sleep(1.45)
event('右键菜单');move(1060,172,.48);cmd('click',3);sleep(.9)
event('打开光影');click(1182,319,1.6)
event('时间轴 / 日间至黄昏');drag(900,423,1085,423,3.1);sleep(1)
event('黄昏至夜间');drag(1085,423,1134,423,2.3);sleep(1)
event('夜间至夕阳');drag(1134,423,1085,423,1.65)
event('日期选择');click(827,294);click(975,354,.7);click(747,355,.6);key('Escape',.55)
event('切换季节');click(964,666,.75);click(1066,666,.8);click(1159,666,1)
event('天文详情');key('F7',1.55)
event('光影巡游');click(779,659,2.2)
event('回到夏至上午');click(1126,374,.15);cmd('type','--delay','100','0936');key('Return',.9)
event('窗向与灯光');click(740,121,1)
move(403,509);cmd('mousedown',1)
motion([(403+83*sin(q*pi/180),426-83*cos(q*pi/180)) for q in range(180,89,-1)],1.65)
cmd('mouseup',1);sleep(1)
click(1114,556,.78);click(1048,558,.6);click(1043,686,.65)
event('粉笔字 / 字号与位置');click(550,121,.96)
drag(1046,496,843,496,1.30);drag(911,550,1063,550,.88)
click(1181,205,.6);click(1181,205,.7)
click(1043,689,.55);click(1153,689,1.35)
event('显示与性能');click(837,120,1.25)
event('主题与可读性');click(934,121,.8);click(1152,291,1.15);click(986,291,.8)
event('关于风铃');click(1028,120,1.28)
event('返回上海实时');key('r',1.2);key('Escape',.6);move(1365,766,.5);sleep(1.9)
event('结束')
