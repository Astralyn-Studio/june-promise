import csv,statistics as st,pathlib,sys
print('case n seconds fps work cpu p50 p95 p99 MiB | stages ms (wait overlaps)')
for path in sorted(pathlib.Path(sys.argv[1]).glob('*.frames')):
 with path.with_suffix('.csv').open() as f:r=list(csv.reader(f))[1]
 with path.open() as f:
  rows=[list(map(float,x)) for x in list(csv.reader(f))[1:]]
 print(path.stem,*r[6:7],r[5],r[7],round(st.mean(sum(x[:12]) for x in rows),2),r[12],r[16],r[9],r[17],r[13],'|',*[round(st.mean(a),2) for a in list(zip(*rows))[:13]])
