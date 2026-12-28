#include "../src/finish.hpp"
#include <fstream>
#include <chrono>
#include <iostream>
#include <cassert>
using namespace june;
int main(int argc,char**argv){
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),out;
 if(argc>8){
  sun::lat=std::stod(argv[7]);
  sun::lon=std::stod(argv[8]);
 }
 Film f(raw.data(),raw.size());light::Atmosphere stage(f);
 int mode=atoi(argv[1]),count=atoi(argv[2]);double hour=atof(argv[3]);
 int date=argc>4?atoi(argv[4]):20270621;
 double midnight=86400.*dateSerial(date)-sun::zoneSeconds;
 light::Finish finish;
 int level=argc>5?std::clamp(atoi(argv[5]),0,2):0;
 int bearing=argc>6?std::clamp(atoi(argv[6]),0,359):defaults::bearing;
 finish.configure(f,level);
 Options opt;opt.scale=92;opt.visible=0;
 meteo::Sample live;
 if(mode==-3){
  std::ifstream data("pudong/evidence/current.json");
  if(!meteo::parse(std::string(std::istreambuf_iterator<char>(data),{}),1798393208,live))return 2;
 }
 double duration=0;
 size_t litPixels=0;
 // Allow moving fabric and water to settle before single-frame comparisons.
 if(count==1&&mode>0){
  for(int i=0;i<60;i++)stage.frame(f,out,midnight+3600*hour,bearing,0,meteo::trial(mode==10?4:mode),.1f);
  if(mode==10){
   for(int i=0;i<48;i++)stage.frame(f,out,midnight+3600*hour,bearing,0,meteo::trial(1),.1f,.72f);
   mode=1;
  }
 }
 for(int n=0;n<count;n++){
  double t=double(n)/count;
  int type=mode==-1?(t<.11?1:t<.21?2:t<.31?3:t<.41?8:t<.64?4:t<.73?3:1):mode==-2?1:mode;
  double utc=mode==-3?live.fetched:midnight+3600*(mode==-2?4+t*18:mode==-4?14+t*4:hour);
  auto start=std::chrono::steady_clock::now();
  auto s=stage.frame(f,out,utc,bearing,0,mode==-3?live:meteo::trial(mode==-4?1:type),1.f/30,mode<0?.85f:22.f);
  litPixels=stage.rays.size();
  finish.compose(f,stage,s,out,128,opt,0,1,std::min(1.f,.79f+.21f*s.light+.11f*s.lamp));
  duration+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  if(!getenv("BENCH"))fwrite(finish.canvas.data(),1,finish.canvas.size(),stdout);
 }
 fprintf(stderr,"preset=%d frames=%d render_ms=%.3f res=%dx%d merges=%u bearing=%d projected_pixels=%zu\n",
         mode,count,1000*duration/count,finish.width,finish.height,stage.pane.merges,bearing,litPixels);
}
