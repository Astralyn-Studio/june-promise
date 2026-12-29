// Deterministic offline film recorder. Same frame(), cloth, water and
// compose() as JunePromise.exe. The weather response alone is sped up 30x.
#include "../src/finish.hpp"
#include <fstream>
#include <cstdio>
#include <cassert>
using namespace june;
int main(){
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),picture;
 Film film(raw.data(),raw.size());
 light::Atmosphere stage(film);
 light::Finish finish;
 finish.configure(film,0);
 Options opt;opt.scale=92;opt.visible=1;
 double day=dateSerial(20270621)*86400.-sun::zoneSeconds;
 for(int i=-60;i<900;i++){
  int id=i<95?1:i<152?2:i<210?8:i<375?4:i<430?8:1;
  double hour=17.5;
  if(i>=600)hour+=std::min(1.,(i-600)/240.)*2.5;
  auto sky=stage.frame(film,picture,day+hour*3600,330,0,meteo::trial(id),1.f/30,22.f/30);
  if(i<0)continue;
  finish.compose(film,stage,sky,picture,50,opt,0,1,std::min(1.f,.79f+.21f*sky.light+.11f*sky.lamp));
  if(i%15==0)fprintf(stderr,"%d,%.5f,%d,%.3f,%.3f,%.3f,%zu,%u,%.5f\n",i,hour,id,
    stage.field.v.cloud,stage.field.v.rain,stage.field.wet,stage.pane.drops.size(),stage.pane.merges,sky.direct);
  size_t bytes=finish.canvas.size();
  if(fwrite(finish.canvas.data(),1,bytes,stdout)!=bytes)return 1;
 }
}
