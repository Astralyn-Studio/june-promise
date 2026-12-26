set -euo pipefail
mkdir -p build preview
g++ -O3 -ffast-math -std=c++17 src/proof.cpp -lzstd -pthread -o build/parallel
for m in 01 02 03 04 05 06;do
 d=2027${m}21
 build/parallel "$d" 18.1666666667 0 1 2>build/"$d".csv | convert -size 1672x941 -depth 8 bgra:- -alpha off -quality 97 preview/"$d"-1810.jpg
done
python3 - <<'PY'
import subprocess as sp,csv
from pathlib import Path
def font(s):return sp.check_output(['fc-match','-f','%{file}',s]).decode()
ser=font('Noto Serif CJK SC:style=Bold')
sans=font('Noto Sans CJK SC')
def label(img,x,y,s,size,col,f=sans):
 img.extend(['-font',f,'-fill',col,'-pointsize',str(size),'-annotate','+'+str(x)+'+'+str(y),s])
p=['convert','-size','2020x2050','xc:#112339']
label(p,40,82,'六月之约',60,'#fff0cc',ser)
label(p,370,80,'上海   /   2027 年上半年',35,'#c8dfed')
label(p,1385,80,'同一扇窗     ·     每月 21 日   18:10',35,'#fff0cc')
p+=['-stroke','#456070','-strokewidth','2','-draw','line 40,120 1980,120','-stroke','none']
for j,r in enumerate([r for r in csv.DictReader(open('tests/2027.csv')) if r['date'].endswith('-21')][:6]):
 d=r['date'].replace('-','')
 a=float(Path('build/'+d+'.csv').read_text().split(',')[2])
 x=40+j%2*980;y=213+j//2*610
 label(p,x,y-25,r['date'][5:7]+' 月',40,'#fff0cc',ser)
 label(p,x+201,y-25,'太阳高度  %+.1f°'%a,31,'#bfddf2')
 label(p,x+768,y-25,'日落  '+r['set'],31,'#ffdbc5')
 p+=['(','preview/'+d+'-1810.jpg','-resize','960x540!',')','-geometry','+%d+%d'%(x,y),'-composite']
label(p,40,2022,'南向窗   /   自动照明      ·      画面中的 128 天为板书示例',27,'#b6cedf')
p+=['-quality','96','preview/Shanghai.jpg']
sp.run(p,check=True)
PY
