"""Summarize single-run CSVs without merging repeated samples or changing units."""
from pathlib import Path
import csv,sys
root=Path(sys.argv[1])
allrows=[]
for version in ['old','new','compat','eco']:
 for p in sorted(root.glob(version+'-*.csv')):
    with p.open() as stream:
        row,=csv.DictReader(stream)
    raw=p.with_suffix('.frames')
    assert raw.exists() and len(raw.read_text().splitlines())>=int(row['intervals'])
    allrows.append(dict(run=p.stem,**row))
with (root/'summary.csv').open('w') as stream:
 w=csv.DictWriter(stream,fieldnames=allrows[0].keys(),lineterminator='\n')
 w.writeheader();w.writerows(allrows)
for row in allrows:
 print('| '+' | '.join(row[k] for k in ['run','present_fps','interval_p95_ms','p99_ms','cpu_pct_of_one_core','peak_working_set_MiB'])+' |')
