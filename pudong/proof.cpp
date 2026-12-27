#include "../src/pudong.hpp"
#include <fstream>
#include <chrono>
#include <iostream>
#include <cassert>
using namespace june;
int main(int argc,char**argv){
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),out;
 Film f(raw.data(),raw.size());light::Atmosphere stage(f);
 int mode=atoi(argv[1]),count=atoi(argv[2]);double hour=atof(argv[3]);
 int date=argc>4?atoi(argv[4]):20270621;
 double midnight=86400.*dateSerial(date)-28800;
 Chalk ink;Options opt;opt.scale=92;ink.build(f,128,opt);
 meteo::Sample live;
 if(mode==-3){
  std::ifstream data("pudong/evidence/current.json");
  if(!meteo::parse(std::string(std::istreambuf_iterator<char>(data),{}),1798393208,live))return 2;
 }
 double duration=0;
 // Allow moving fabric and water to settle before single-frame comparisons.
 if(count==1&&mode>0)for(int i=0;i<60;i++)stage.frame(f,out,midnight+3600*hour,260,0,meteo::trial(mode),.1f);
 for(int n=0;n<count;n++){
  double t=double(n)/count;
  int type=mode==-1?(t<.11?1:t<.21?2:t<.31?3:t<.41?8:t<.64?4:t<.73?3:1):mode==-2?(t<.70?1:4):mode;
  double utc=mode==-3?live.fetched:midnight+3600*(mode==-2?4+t*18:hour);
  auto start=std::chrono::steady_clock::now();
  auto s=stage.frame(f,out,utc,260,0,mode==-3?live:meteo::trial(type),1.f/30,mode<0?.85f:22.f);
  ink.draw(out,.89f+.11f*s.light);
  duration+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  if(!getenv("BENCH"))fwrite(out.data(),1,out.size(),stdout);
 }
 fprintf(stderr,"preset=%d frames=%d render_ms=%.3f res=1672x941\n",mode,count,1000*duration/count);
}
