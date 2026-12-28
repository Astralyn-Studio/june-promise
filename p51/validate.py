"""Compare the shipping C++ equations against PyEphem at the same UTC instants."""
import csv
from datetime import datetime, timedelta, timezone
import math
from pathlib import Path
import statistics
import subprocess
import sys

import ephem

lat, lon, folder = sys.argv[1:]
out = Path(folder)
out.mkdir(exist_ok=True, parents=True)
observer = ephem.Observer()
observer.lat, observer.lon = lat, lon
observer.elevation = observer.pressure = 0
body = ephem.Sun()
zone = timezone(timedelta(hours=8))
first = datetime(2027, 1, 1, tzinfo=zone)
names = ['rise', 'set', 'dawn', 'dusk']
metrics = {name: [] for name in names + ['daylength', 'altitude', 'azimuth']}
rows = subprocess.check_output(['build/solar-ref', lat, lon], text=True).splitlines()
assert len(rows) == 365
misses = set()
with (out/'daily.csv').open('w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(['date']+[name+'_'+part for name in names for part in
                     ['app', 'ephem', 'signed_error_s']]+['length_s','length_error_s','max_alt_deg_error','max_az_deg_error'])
    for i, line in enumerate(rows):
        current = first + timedelta(days=i)
        start = current.astimezone(timezone.utc)
        app = list(map(float, line.split()))
        row = [current.date()]
        errors = []
        for j, name in enumerate(names):
            observer.date = start
            observer.horizon = str(-0.833 if j < 2 else -6.0)
            event = observer.next_rising if j%2 == 0 else observer.next_setting
            ref = event(body, use_center=True).datetime().replace(tzinfo=timezone.utc)
            delta = app[j] - ref.timestamp()
            if abs(delta) >= 60:
                misses.add(str(current.date())+' '+name)
            errors.append(delta)
            metrics[name].append(abs(delta))
            row.extend([datetime.fromtimestamp(app[j], zone).strftime('%H:%M:%S.%f')[:-3],
                        ref.astimezone(zone).strftime('%H:%M:%S.%f')[:-3], round(delta, 3)])
        length_error = errors[1]-errors[0]
        metrics['daylength'].append(abs(length_error))
        row.extend([round(app[1]-app[0], 3),round(length_error, 3)])
        for hour in range(24):
            observer.date = start + timedelta(hours=hour)
            body.compute(observer)
            metrics['altitude'].append(abs(app[4+hour*2]-math.degrees(body.alt)))
            metrics['azimuth'].append(abs(math.remainder(app[5+hour*2]-math.degrees(body.az),360)))
        row.extend(round(max(metrics[k][-24:]),6) for k in ('altitude','azimuth'))
        writer.writerow(row)
with (out/'validation.txt').open('w') as file:
    print('PyEphem',ephem.__version__, 'pressure=0, elevation=0, center -0.833/-6 deg',file=file)
    for key, values in metrics.items():
        for count in (181,365):
            samples=values[:count*(len(values)//365)]
            print(key,count, 'MAE %.6f max %.6f'%(statistics.mean(samples),max(samples)),file=file)
    print('>=60s',sorted(misses),file=file)
if misses:
    raise SystemExit(1)
