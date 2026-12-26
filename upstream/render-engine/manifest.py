from pathlib import Path
import json,subprocess as sp,hashlib
def dump(p,a):Path(p).write_text(json.dumps(a,ensure_ascii=False,indent=2)+'\n')
l=json.loads(Path('prior/layers.json').read_text())
l.update(schema=2,project='June Promise · Stage A.1 r3',timezone='Asia/Shanghai',sample={'days':128,'date':None})
l['time'].update(duration=15,frames=450,phase='2*pi*(frame%450)/450',responseHz=120)
l['checks'][2]='../releases/Breeze.jpg'
for z in l['layers']:
 if z['name']=='voile':
  z.pop('hemMaxPx');z.update(motion='silk.h / two triangulated surfaces, elastic response, depth arc, transmission',pinsY=[44,157],nodesPerPanel=[63,151],observations='../tests/cloth.csv')
 if z['name']=='leaf-clusters': z.pop('amplitudePx');z.update(motion='wind.h and scene.cpp, upper boughs plus low canopy')
 if z['name']=='light-difference':z.update(op='remove isolated light in linear RGB, transport within receiver, add attenuated energy')
dump('art/layers.json',l)
out=[]
for p in sorted(Path('.').rglob('*')):
 if p.parts[0]=='cache' or p.suffix not in ('.png','.jpg','.mp4'):continue
 video=p.suffix=='.mp4'
 if video:
  w,h=map(int,sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=width,height','-of','csv=p=0',str(p)]).split(b','));alpha=False
 else:
  x,y,channels,*meta=sp.check_output(['identify','-format','%w %h %[channels] %[opaque]',str(p)]).decode().split()
  w,h=int(x),int(y);alpha=meta[-1].lower()=='false'
 role='构图与动画检验帧'
 if p.parts[0]=='art':role=p.parent.name+' / '+p.stem
 if p.parts[0]=='mobile-preview':role='审阅页 / '+p.stem
 if p.parts[0]=='releases':role='交付 / '+p.stem
 origin='1672×941 派生原画与程序合成'
 if 'source' in p.parts:origin='继承 ImageGen 试画' if 'clean' in p.name else '继承 ImageGen 局部补窗'
 if p.stem=='chalk':origin='letter.js 独立生成 1536×1536 字形图集'
 if p.stem.startswith('screen'):origin='Chromium 视口截图'
 if p.stem.startswith('Compare'):origin='新旧 1080p 实片原尺寸裁切并排'
 if p.stem=='UHD-proof':origin='1672×941 背景 Lanczos 放大，3840×2160 重新栅格化字形'
 version='A' if 'source' in p.parts or 'prior' in p.parts else 'A.1 r3'
 if 'experiments' in p.parts:version='A.1 '+p.stem
 out.append(dict(path=str(p),size=[w,h],origin=origin,version=version,transparentPixels=alpha,role=role,redrawn='局部纱面重构' if p.stem=='veil' else '继承补绘' if 'source' in p.parts else '程序或合成',upscaled=w>1672 or p.stem in ['Compare','Day-change','next-day'],sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
dump('art/assets.json',out)
