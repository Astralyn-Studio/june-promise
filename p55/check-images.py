from pathlib import Path
import hashlib
from PIL import Image,ImageChops,ImageStat
def read(p):
 w=int(p.name.split('-')[1])
 return Image.frombytes('RGB',(w,w*9//16),p.read_bytes(),'raw','BGRX')
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
shots=sorted(Path('art').glob('old-*.raw'))
assert len(shots)==22
print('scene,old_SHA256,new_SHA256,identical_BGRA')
for old in shots:
 new=old.with_name(old.name.replace('old-','new-'))
 a,b=digest(old),digest(new)
 print(old.stem[4:],a,b,int(a==b),sep=',')
 if not a==b:
  d=ImageChops.difference(read(old),read(new))
  print(d.getbbox(),d.getextrema(),ImageStat.Stat(d).mean,file=__import__('sys').stderr)
