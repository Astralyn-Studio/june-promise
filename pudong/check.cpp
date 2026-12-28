#include "../src/finish.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace june;
int main(){
 using namespace meteo;
 std::ifstream data("pudong/evidence/current.json");
 std::string json(std::istreambuf_iterator<char>(data),{});
 Sample a;
 const long long now=1798393208;
 assert(parse(json,now,a)&&a.wind>2&&a.temp<0&&a.snow==0&&a.rain==0);
 assert(a.fresh(now)&&!a.fresh(now+2800));
 assert(!parse(json,now+2800,a)&&!parse(json,now-1800,a));
 assert(!parse("{}",now,a)&&!parse("{\"current\":{\"time\":null}}",now,a));
 auto alter=[](std::string &s,std::string k,std::string v){
  auto p=s.rfind("\""+k+"\":");assert(p!=s.npos);p+=k.size()+3;
  s.replace(p,s.find_first_of(",}",p)-p,v);
 };
 alter(json,"precipitation","1.50");alter(json,"rain","1.50");alter(json,"weather_code","63");
 assert(parse(json,now,a)&&a.rain==6.f&&a.snow==0);
 alter(json,"rain","0.5");alter(json,"snowfall","0.7");
 assert(parse(json,now,a)&&a.rain==2.f&&fabs(a.snow-2.8)<.01);
 alter(json,"wind_speed_10m","-9");
 assert(!parse(json,now,a));
 assert(locations[0].id()!=locations[1].id());
 assert(locations[0].path().find("31.23995&longitude=121.50094")!=std::string::npos);
 assert(days(20270102,86400LL*dateSerial(20270102)-28801)==1&&days(20270102,86400LL*dateSerial(20270102)-28800)==0);
 assert(days(20270201,86400LL*dateSerial(20270131)-28800)==1);
 assert(days(20270201,86400LL*dateSerial(20270202)-28800)==0);
 assert(days(0,0)==-1&&dateSerial(20270229)==-1&&dateSerial(20280229)>0);
 assert(!a.fresh(0)&&!a.fresh(4102444800LL));
 std::ifstream live("p5/evidence/p5/current.json");
 Sample observed;
 assert(parse(std::string(std::istreambuf_iterator<char>(live),{}),1798458487,observed));
 assert(observed.code==0&&observed.vis==19200&&observed.rain==0);
 Blend field;field.update(trial(1),.03);field.update(trial(4),1);assert(field.v.rain>0&&field.v.rain<1);
 for(int i=0;i<150;i++)field.update(trial(4),1);
 assert(field.wet>.9);field.update(trial(1),1);assert(field.wet>.8);
 for(int i=0;i<400;i++)field.update(trial(1),1);
 assert(field.wet==0);
 int checks=0;
 for(int i=0;i<181;i++){
  double t=86400.*(dateSerial(20270101)+i)-28800;
  sun::Day day(t);assert(day.rise<t+8*3600&&day.set>t+16*3600&&day.dawn<day.rise);
  for(int hr=0;hr<24;hr++)for(int bearing:{0,90,180,270}){
   light::Sky s(t+hr*3600,bearing,0);
   if(s.alt<=0||s.orientation<.002f)assert(s.direct<.001f);
   checks++;
  }
 }
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),out;
 Film f(raw.data(),raw.size());
 for(int i:{1,2,3,4,5,6,7,8,9}){
  light::Atmosphere sim(f);
  auto s=sim.frame(f,out,86400.*dateSerial(20270621)+8*3600,260,0,trial(i),1.f/30);
  if(i==1)assert(s.direct>.5);
  if(i==4||i==7)assert(s.direct==0);
  assert(out.size()==1672*941*4);
 }
 assert(!light::glassAt(125,378)&&!light::glassAt(310,302)&&!light::glassAt(201,545));
 light::Atmosphere stage(f);
 assert(!stage.pane.paneWet(288,302,true)&&stage.pane.paneWet(288,302,false));
 double utc=86400.*dateSerial(20270621)+8*3600;
 assert(light::Sky(utc,260,0).direct>.5f&&light::Sky(utc,80,0).direct==0);
 for(int n=0;n<60;n++)stage.frame(f,out,utc,260,0,trial(4),.1f);
 assert(stage.pane.merges>0&&stage.field.wet>.9f);
 for(auto drop:stage.pane.drops)assert(stage.pane.paneWet(int(drop.x),int(drop.y),true));
 light::Finish finish;
 auto sky=stage.frame(f,out,utc,260,0,trial(4),.033f);
 for(int level:{0,1,2,0}){
  finish.configure(f,level);
  finish.compose(f,stage,sky,out,1,Options{},1,1,.95f);
  assert(finish.canvas.size()==size_t(finish.width*finish.height*4));
  Bytes first=finish.canvas;
  finish.compose(f,stage,sky,out,1,Options{},1,1,.95f);
  assert(first==finish.canvas);
  finish.compose(f,stage,sky,out,0,Options{},2,1,.95f);
  assert(first!=finish.canvas);
 }
 std::cout<<"P5 quality switching, wet pane, 260-degree incidence, monthly boundaries and cached redraw passed\n";
 std::cout<<checks<<" solar samples, 9 scenes, precipitation, stale data, smoothing, wetness, location and date checks passed.\n";
}
