from pathlib import Path as P
import hashlib,zipfile,json
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for data in iter(lambda:f.read(1048576),b''):h.update(data)
 return h.hexdigest()
def collect(root):
 return sorted(p for p in root.rglob('*') if p.is_file() and p.parts[0]!='build' and p.name!='SHA256SUMS' and p.suffix not in ['.zip','.pyc'])
def sums(root,files):
 index=root/'SHA256SUMS'
 index.write_text(''.join(sha(p)+'  '+p.relative_to(root).as_posix()+'\n' for p in files))
 return files+[index]
def write(name,root,files):
 out=P('../..')/(name+'.zip');assert not out.exists()
 draft=out.with_suffix('.partial')
 with zipfile.ZipFile(draft,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=2) as z:
  for p in files:z.write(p,name+'/'+p.relative_to(root).as_posix())
 with zipfile.ZipFile(draft) as z:
  assert not z.testzip()
  for p in files:assert hashlib.sha256(z.read(name+'/'+p.relative_to(root).as_posix())).hexdigest()==sha(p)
 draft.rename(out)
 out.with_suffix('.sha256').write_text(sha(out)+'  '+out.name+'\n')
 print(out,len(files),out.stat().st_size,sha(out))
write('JunePromise-Solar-P2-x64',P('portable'),sums(P('portable'),collect(P('portable'))))
source=collect(P('.'))+[P('upstream/SHA256SUMS'),P('portable/SHA256SUMS'),P('build/solar.jpf')]
write('JunePromise-Solar-P2-Project',P('.'),sums(P('.'),source))
