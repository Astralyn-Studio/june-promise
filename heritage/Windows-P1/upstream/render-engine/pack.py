from pathlib import Path
import hashlib,zipfile,json
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
paths=[p for p in sorted(Path('.').rglob('*')) if p.is_file() and p.parts[0]!='cache' and p!=Path('SHA256SUMS') and not p.name.endswith('.zip')]
for n in ('day','empty'):
 listing=Path('cache/chunks/'+n+'.list')
 paths.append(listing)
 for line in listing.read_text().splitlines():paths.append(listing.parent/line.split("'")[1])
m=Path('SHA256SUMS')
m.write_text(''.join(sha(p)+'  '+str(p)+'\n' for p in paths))
paths.append(m)
archive=Path('../../June-Promise-Stage-A1-r3.zip')
if archive.exists():raise SystemExit('已有 r3 归档，另存新版本以保护历史文件')
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=2) as z:
 for p in paths:z.write(p,'Stage-A1-r3/'+str(p))
with zipfile.ZipFile(archive) as z:
 assert z.testzip()==None
 for p in paths:assert hashlib.sha256(z.read('Stage-A1-r3/'+str(p))).hexdigest()==sha(p)
archive.with_suffix('.sha256').write_text(sha(archive)+'  '+archive.name+'\n')
print(len(paths),archive.stat().st_size,sha(archive))
