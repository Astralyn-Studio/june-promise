import ephem as e, json, datetime as dt, math, csv, pathlib
from pathlib import Path
o=e.Observer();o.lat='31.2304';o.lon='121.4737';o.pressure=0;o.elevation=0;s=e.Sun()
us=[];rows=[];ang=[];ev=[]
def hm(m):return '%02d:%02d'%(round(m)//60,round(m)%60)
for item in csv.reader(open('build/measure.csv')):
 d=int(item[0]);date=dt.date(2027,1,1)+dt.timedelta(days=d)
 row=list(map(float,item[1:]))
 p=Path('tests/usno/'+str(date)+'.json')
 if p.exists():
  data=json.loads(p.read_text())['properties']['data']
  for entry in data['sundata']:
   index={'Begin Civil Twilight':2,'Rise':3,'Upper Transit':4,'Set':5,'End Civil Twilight':6}[entry['phen']]
   h,m=map(int,entry['time'].split(':'))
   us.append([str(date),entry['phen'],entry['time'],hm(row[index]),round((row[index]-60*h-m)*60,1)])
 if d<0:continue
 rows.append([date,*[hm(x) for x in row[:9]],*row[9:]])
 if d>180: continue
 start=dt.datetime.combine(date,dt.time())-dt.timedelta(hours=8)
 for j,h in enumerate([6,9,12,15,18]):
  o.date=start+dt.timedelta(hours=h);s.compute(o)
  ang.append((abs(math.degrees(s.alt)-row[11+2*j]),abs((math.degrees(s.az)-row[12+2*j]+180)%360-180)))
 for j,alt in enumerate([-18,-12,-6,-.833]):
  o.horizon=str(alt);o.date=start
  for idx,fn in [(j,o.next_rising),(8-j,o.next_setting)]:
   ref=(fn(s,use_center=True).datetime()-start).total_seconds()
   ev.append(abs(row[idx]*60-ref))
with open('tests/2027.csv','w') as f:
 w=csv.writer(f);w.writerow('date,astroAM,nauticalAM,civilAM,rise,transit,set,civilPM,nauticalPM,astroPM,transit_alt_deg,day_h,alt06,az06,alt09,az09,alt12,az12,alt15,az15,alt18,az18'.split(','));w.writerows(rows)
with open('tests/usno-diff.csv','w') as f:
 w=csv.writer(f);w.writerow(['day','event','usno','p2','delta_s_vs_rounded']);w.writerows(us)
result=dict(days=len(rows),usno_events=len(us),usno_max_s=max(abs(a[-1]) for a in us),pyephem=e.__version__,positions=len(ang),max_alt_deg=max(a[0] for a in ang),max_az_deg=max(a[1] for a in ang),events=len(ev),max_crossing_s=max(ev))
print(result);Path('tests/validation.json').write_text(json.dumps(result,indent=2))
assert len(us)==45 and result['usno_max_s']<120 and max(ev)<120 and result['max_alt_deg']<.1 and result['max_az_deg']<.2
