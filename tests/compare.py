import csv
from pathlib import Path
meta={r['date'].replace('-',''):r for r in csv.DictReader(open('tests/2027.csv'))}
f=Path('build/compare.ass').open('w',encoding='utf-8')
print('''[Script Info]
ScriptType: v4.00+
PlayResX: 960
PlayResY: 1240
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV,Encoding
Style: Date,Noto Serif CJK SC,43,&H00E3F3FF,&H0,&H0,&H0,-1,0,0,0,100,100,2,0,1,0,0,4,0,0,0,1
Style: Time,DejaVu Sans,43,&H00D3EDFF,&H0,&H0,&H0,-1,0,0,0,100,100,1,0,1,0,0,4,0,0,0,1
Style: Data,Noto Sans CJK SC,34,&H00E8DED0,&H0,&H0,&H0,0,0,0,0,100,100,0,0,1,0,0,4,0,0,0,1
[Events]
Format: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text''',file=f)
def ts(i):
 n=round(i*100/30)
 return '0:00:%02d.%02d'%(n//100,n%100)
def put(style,x,y,text,i=0,j=900):
 print(r'Dialogue: 0,%s,%s,%s,,0,0,0,,{\pos(%d,%d)}%s'%(ts(i),ts(j),style,x,y,text),file=f)
for d,label,y in [('20270101','元旦   2027.01.01',40),('20270621','夏至   2027.06.21',660)]:
 date=meta[d]
 put('Date',26,y,label)
 put('Data',322,y,'上海')
 put('Data',659,y,'日出 '+date['rise']+'    日落 '+date['set'])
 rows=list(csv.reader(open('checkpoints/'+d+'.csv')))
 assert len(rows)==900
 for i,hr,alt,pix,lamp in rows:
  n=int(float(hr)*60+1e-6)%1440
  put('Time',389,y+1,'%02d:%02d'%(n//60,n%60),int(i),int(i)+1)
  put('Data',539,y,'%+.1f°'%float(alt),int(i),int(i)+1)
  assert float(alt)>0 or int(pix)==0
