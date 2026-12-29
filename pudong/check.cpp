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
 auto newYear=86400LL*dateSerial(20280101)-28800;
 assert(days(20280101,newYear-1)==1&&days(20280101,newYear)==0);
 assert(days(20280101,newYear+86400)==0);
 assert(sun::midnight(newYear-1)==newYear-86400&&sun::midnight(newYear)==newYear);
 assert(sun::midnight(newYear-7200)==newYear-86400);
 assert(dateSerial(20270431)==-1&&dateSerial(20271301)==-1);
 assert(pollSeconds({},trial(1))==900&&pollSeconds({},trial(4))==300);
 assert(pollSeconds({},trial(6))==600);
 assert(a.distanceKm(locations[0])>=0&&a.distanceKm(locations[0])<50);
 assert(days(20270201,86400LL*dateSerial(20270202)-28800)==0);
 assert(days(0,0)==-1&&dateSerial(20270229)==-1&&dateSerial(20280229)>0);
 assert(!a.fresh(0)&&!a.fresh(4102444800LL));
 std::ifstream live("p5/evidence/p5/current.json");
 Sample observed;
 assert(parse(std::string(std::istreambuf_iterator<char>(live),{}),1798458487,observed));
 assert(observed.code==0&&observed.vis==19200&&observed.rain==0);
 // Distinguish switching source from weather evolution on the same grid.
 Playback session;
 session.advance({trial(5),5},.1f,.1f,22);
 for(int i=0;i<600;i++)session.advance({trial(5),5},.1f,.1f,22);
 assert(session.cover>.95f);
 Sample shower=observed;shower.rain=3;
 for(int i=0;i<120;i++)session.advance({shower,Grid},1.f/30,1.f/30,22);
 assert(!session.transition()&&session.cover==0&&session.wet>0&&session.v.rain==3);
 session.advance({observed,Grid},.1f,.1f,22);
 assert(session.v.rain>2.9f&&session.v.rain<3&&session.wet>0);
 for(int id=1;id<=9;id++){
  session.advance({trial(id),id},.1f,2,22);
  assert(session.advance({observed,Grid},.1f,3.99f,22)&&session.transition());
  session.advance({observed,Grid},.01f,.01f,22);
  assert(!session.transition()&&session.v.rain==0&&session.v.snow==0&&session.v.storm==0);
  assert(session.v.vis==observed.vis&&session.v.cloud==observed.cloud&&!session.wet&&!session.cover);
 }
 assert(meteo::select(0,false,true,a,now+2800).channel==Astronomy);
 assert(meteo::select(0,true,true,a,now).channel==Astronomy);
 assert(meteo::select(0,false,true,a,now).channel==Grid);
 std::cout<<"Playback, snow to wet grid, same-grid smoothing and 9 dry recoveries passed\n";
 Blend field;field.update(trial(1),.03);field.update(trial(4),1);assert(field.v.rain>0&&field.v.rain<1);
 for(int i=0;i<150;i++)field.update(trial(4),1);
 assert(field.wet>.9);field.update(trial(1),1);assert(field.wet>.8);
 for(int i=0;i<400;i++)field.update(trial(1),1);
 assert(field.wet==0);
 int checks=0;
 for(int i=0;i<365;i++){
  double t=86400.*(dateSerial(20270101)+i)-28800;
  sun::Day day(t);assert(day.rise<t+8*3600&&day.set>t+16*3600&&day.dawn<day.rise);
  for(int minute=0;minute<1440;minute+=5)for(int bearing:{0,90,180,270,320,330,340}){
   double utc=t+minute*60;
   auto pos=sun::position(utc);
   light::Sky s(utc,bearing,0);
   const bool eligible=pos.alt>0&&std::abs(std::remainder(pos.az-bearing,360.))<90;
   assert((s.direct>0)==eligible);
   if(eligible)assert(std::isfinite(s.along)&&std::isfinite(s.down)&&s.down>0);
   checks++;
  }
 }
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),out;
 Film f(raw.data(),raw.size());
 for(int i:{1,2,3,4,5,6,7,8,9}){
  light::Atmosphere sim(f);
  auto s=sim.frame(f,out,86400.*dateSerial(20270621)+9.5*3600,330,0,trial(i),1.f/30);
  if(i==1)assert(s.direct>.1f&&!sim.rays.empty());
  if(i==3||i==4||i==7)assert(s.direct==0&&sim.rays.empty());
  assert(out.size()==1672*941*4);
 }
 assert(!light::glassAt(125,378)&&!light::glassAt(310,302)&&!light::glassAt(201,545));
 light::Atmosphere stage(f);
 assert(!stage.pane.paneWet(288,302,true)&&stage.pane.paneWet(288,302,false));
 double utc=86400.*dateSerial(20270621)+8*3600;
 assert(light::Sky(utc,260,0).direct>.5f&&light::Sky(utc,80,0).direct==0);
 auto noSun=[&](double t,int bearing){
  auto key=stage.frame(f,out,t,bearing,0,trial(1),.033f);
  assert(key.direct==0&&stage.rays.empty());
 };
 double noon=utc-4*3600;
 double evening=utc+1.5*3600;
 assert(sun::incidence({0,0,0,20,240},330)==0);
 assert(sun::incidence({0,0,0,20,60},330)==0);
 assert(sun::incidence({0,0,0,0,330},330)==0);
 noSun(noon,330);
 auto incoming=stage.frame(f,out,evening,330,0,trial(1),.033f);
 assert(incoming.direct>0&&!stage.rays.empty());
 assert(!stage.projected.empty());
 auto projected=stage.projected;
 stage.frame(f,out,evening,330,0,trial(1),.01f);
 assert(stage.projected==projected);
 stage.horizon=30;
 noSun(evening,330);
 stage.horizon=0;
 noSun(evening,150);
 noSun(utc+4*3600,330);
 for(int n=0;n<60;n++)stage.frame(f,out,utc,260,0,trial(4),.1f,.1f);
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
 // Switch quality in the middle of a date crossfade. Old byte offsets must
 // never reach the smaller canvas, even when a prior transition is active.
 finish.configure(f,2);finish.compose(f,stage,sky,out,50,Options{},3,.45f,.9f);
 finish.configure(f,0);finish.compose(f,stage,sky,out,49,Options{},4,.5f,.9f);
 assert(finish.prior.ink.empty());
 finish.configure(f,1); // exercise both parallel bands in the refresh check
 Options blank;blank.visible=0;
 finish.compose(f,stage,sky,out,0,blank,5,1,1);
 auto noInk=finish.canvas;
 finish.compose(f,stage,sky,out,0,blank,5,1,1);
 assert(finish.canvas==noInk);
 // Compare incremental refresh with the full image, including every strip
 // on the boundary of the gauze rectangle. Equivalent to GDI update coverage.
 for(int t=0;t<8;t++){
  auto key=stage.frame(f,out,utc,260,0,trial(7),.08f,.4f);
  finish.compose(f,stage,key,out,0,blank,5,1,1);
  for(auto r:finish.updates){
   assert(r.x>=0&&r.y>=0&&r.x+r.w<=finish.width&&r.y+r.h<=finish.height);
   for(int j=0;j<r.h;j++){
    auto pos=((r.y+j)*finish.width+r.x)*4;
    memcpy(noInk.data()+pos,finish.canvas.data()+pos,r.w*4);
   }
  }
  assert(noInk==finish.canvas);
  finish.refresh=true;
  finish.compose(f,stage,key,out,0,blank,5,1,1);
  assert(noInk==finish.canvas);
 }
 auto& pane=stage.pane;
 assert(!pane.drops.empty());
 Bytes drops=out;
 light::Finish::beads(stage,sky,out,drops,light::W,light::H);
 int beads=0;
 for(int i=0;i<light::N;i++)if(memcmp(&out[4*i],&drops[4*i],4)){
  ++beads;assert(pane.paneWet(i%light::W,i/light::W,true));
 }
 assert(beads>0);
 auto before=stage.level;
 auto switching=stage.frame(f,out,utc,260,2,trial(1),.08f,.01f);
 assert(switching.lamp>0&&switching.lamp<before);
 assert(!pane.drops.empty()&&stage.field.wet>.7f);
 stage.water=false;
 stage.frame(f,out,utc,260,2,trial(1),.08f,.01f);
 assert(pane.drops.empty());
 for(float d:pane.dew)assert(d==0);
 std::cout<<"Resolution crossfade, blank board, dirty rectangles, wet-glass clipping, lamp fade and clearing passed\n";
 std::cout<<"Quality switching, wet pane, reference coordinates, 330-degree projection and incidence boundaries passed\n";
 for(int i=1;i<=4;i++)assert(light::Finish::level(3840,2160,i)==(i==4?0:i-1));
 assert(light::Finish::level(2560,1440,0)==1);
 stage.pane.economy=true;
 for(int id=1;id<=9;id++){
  stage.frame(f,out,evening,330,0,trial(id),.1f,22,id,2);
  for(int k=0;k<40;k++)stage.frame(f,out,evening,330,0,observed,.1f,22,Grid,.1f);
  assert(stage.pane.drops.empty()&&stage.pane.fadingDrops.empty()&&!stage.pane.residue);
  assert(!stage.field.transition()&&!stage.field.cover&&!stage.field.wet);
 }
 std::cout<<"Compatibility quality selection and 9 simulated returns to the dry grid passed\n";
 std::cout<<checks<<" solar samples, 9 scenes, precipitation, stale data, smoothing, wetness, location and date checks passed.\n";
}
