"""Create a disposable instrumented translation unit. Excluded from release builds."""
from pathlib import Path
s=Path('src/app.cpp').read_text()
anchor='  if(perf.g.step!=priorStep)'
assert anchor in s
s=s.replace(anchor,'''  // F2 and F3 advance the governor with deterministic overload / spare
  // time. Leave the app, panel and real renderer running on their own clock.
  static int mode=0;
  if(GetAsyncKeyState(VK_F2)&0x8000)mode=1;
  if(GetAsyncKeyState(VK_F3)&0x8000)mode=2;
  if(perf.active&&!panel&&mode){
   for(int i=0;i<10;i++){
    bool slow=mode==1;
    perf.g.sample(slow?.05:1./30,slow?.046:.009,30,true);
    if(perf.g.changes==(slow?2:4)){
     mode=0;break;
    }
   }
  }
'''+anchor)
# Keep real values on the panel. Replace controller input only in this build.
Path('build/performance.hpp').write_text(Path('src/performance.hpp').read_text().replace('g.sample(dt,elapsed,rate,rates);','(void)dt;(void)rates;'))
Path('build/fixture.cpp').write_text(s)
