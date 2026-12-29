#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <string>
#include "location.hpp"
namespace meteo {
struct Point{
 int lat=defaults::latitude,lon=defaults::longitude;
 bool operator==(Point b)const{return lat==b.lat&&lon==b.lon;}
 std::string id()const{return std::to_string(lat)+"_"+std::to_string(lon);}
 std::string path()const{
  char s[120];snprintf(s,sizeof s,"/v1/forecast?latitude=%.5f&longitude=%.5f",lat/1e5,lon/1e5);
  return std::string(s)+"&current=temperature_2m,relative_humidity_2m,precipitation,rain,snowfall,weather_code,cloud_cover,wind_speed_10m,wind_direction_10m,wind_gusts_10m,visibility&wind_speed_unit=ms&timeformat=unixtime&timezone=Asia%2FShanghai&forecast_days=1";
 }
};
constexpr Point locations[]={{},
                             {3120861,12160889},{3119806,12169361},{3105886,12175625}};
struct Sample{
 int code=1;
 float cloud=.22f,rain=0,snow=0,wind=2,dir=150,gust=4,vis=26000,temp=19,rh=54,storm=0;
 long long valid=0,fetched=0;
 double gridLat=91,gridLon=181;
 double distanceKm(Point place)const{
  if(std::abs(gridLat)>90||std::abs(gridLon)>180)return -1;
  constexpr double rad=.017453292519943295;
  double a=place.lat/1e5*rad,b=gridLat*rad;
  double x=sin((b-a)/2),y=sin((gridLon-place.lon/1e5)*rad/2);
  return 12742*asin(sqrt(std::clamp(x*x+cos(a)*cos(b)*y*y,0.,1.)));
 }
 bool fresh(long long now)const{
  return valid>0&&fetched>0&&valid<=now+120&&fetched<=now+120&&now-valid<=2700&&now-fetched<=2700;
 }
};
inline int type(int c){
 if(c>=95)return 7;
 if((c>=71&&c<=77)||c==85||c==86)return 5;
 if(c==45||c==48)return 6;
 if(c>=51)return 4;
 return c<=1?1:c;
}
inline Sample trial(int n){
 Sample w;
 switch(n){
 case 1:w.cloud=.06;w.code=0;break;
 case 2:w.cloud=.55;w.code=2;w.wind=4;break;
 case 3:w.cloud=1;w.code=3;w.vis=9500;break;
 case 4:case 7:case 8:case 9:
 w.code=n==7?95:n==8?51:65;w.storm=n==7;w.rain=n==7?23:n==8?.45:n==9?1.8:10;w.cloud=.99;w.vis=n==8?5100:1800;w.rh=97;w.wind=n==7?10:5;w.gust=w.wind*1.8f;
 if(n==9){w.snow=1.4;w.temp=1;}break;
 case 5:w.code=73;w.snow=2.7;w.cloud=.94;w.vis=2700;w.temp=-2;w.rh=91;break;
 case 6:w.code=45;w.vis=350;w.rh=99;w.cloud=.89;w.wind=.6;w.gust=1;break;
 }
 return w;
}
// Only the numeric fields of Open-Meteo's current object are accepted.
inline bool parse(const std::string& s,long long now,Sample& result){
 auto p=s.find("\"current\"");if(p==s.npos)return false;
 p=s.find('{',p);auto end=s.find('}',p);if(end==s.npos||s.size()>65536)return false;
 auto a=s.substr(p,end-p+1);bool ok=true;
 auto num=[&](const char*key,double lo,double hi){
  auto k=a.find(std::string("\"")+key+"\"");
  if(k==a.npos||(k=a.find(':',k))==a.npos){ok=false;return 0.;}
  const char* start=a.c_str()+k+1;char* e=nullptr;double x=strtod(start,&e);
  if(e==start||!(x>=lo&&x<=hi)){ok=false;return 0.;}
  while(*e==' '||*e=='\n'||*e=='\r'||*e=='\t')++e;
  if(*e!=','&&*e!='}')ok=false;
  return x;
 };
 Sample w;
 std::string current=std::move(a);
 a=s.substr(0,p);
 if(a.find("\"latitude\"")!=a.npos&&a.find("\"longitude\"")!=a.npos){
  w.gridLat=num("latitude",-90,90);
  w.gridLon=num("longitude",-180,180);
 }
 a=std::move(current);
 w.valid=(long long)num("time",1,4102444800.);w.fetched=now;
 double seconds=num("interval",60,3600);
 if(!ok)return false;
 w.temp=num("temperature_2m",-95,65);w.rh=num("relative_humidity_2m",0,100);
 w.cloud=num("cloud_cover",0,100)/100;w.wind=num("wind_speed_10m",0,130);
 w.dir=num("wind_direction_10m",0,360);w.gust=num("wind_gusts_10m",0,170);
 w.vis=num("visibility",0,500000);w.code=int(num("weather_code",0,99));
 double total=num("precipitation",0,500),liquid=num("rain",0,500),cm=num("snowfall",0,150);
 if(!ok||!w.fresh(now))return false;
 // Liquid equivalent and snow depth have different units. Rates are interval means.
 bool ice=type(w.code)==5;
 w.rain=(cm>0||ice?liquid:total)*3600/seconds;
 w.snow=cm*3600/seconds;
 if(ice&&cm==0&&total>liquid)w.snow=.7*(total-liquid)*3600/seconds;
 w.storm=w.code>=95;result=w;return true;
}
inline int pollSeconds(const Sample& old,const Sample& next){
 bool changing=old.valid&&(std::abs(next.cloud-old.cloud)>.24f||
               std::abs(next.gust-old.gust)>4||std::abs(next.vis-old.vis)>5000);
 if(next.rain>0||next.snow>0||next.storm||changing)return 300;
 return next.cloud>.65f||next.vis<5000||next.gust>10?600:900;
}
struct Blend {
 Sample v;float wet=0,cover=0;bool ready=false;
 void update(Sample b,float dt,float tau=24){
  if(!ready){v=b;ready=true;}
  approach(b,1-expf(-dt/tau));
  deposit(dt);
 }
 void approach(const Sample& b,float k){
  v.code=b.code;v.valid=b.valid;v.fetched=b.fetched;v.gridLat=b.gridLat;v.gridLon=b.gridLon;
  auto follow=[k](float& a,float t){a+=k*(t-a);};
  follow(v.cloud,b.cloud);follow(v.wind,b.wind);follow(v.rain,b.rain);follow(v.snow,b.snow);
  follow(v.temp,b.temp);follow(v.rh,b.rh);follow(v.gust,b.gust);follow(v.storm,b.storm);
  v.dir+=k*std::remainder(b.dir-v.dir,360.f);
  v.vis=expf(logf(std::max(v.vis,20.f))*(1-k)+logf(std::max(20.f,b.vis))*k);
 }
 void deposit(float dt){
  wet=std::clamp(wet+dt*(std::min(v.rain,8.f)*.048f-.014f),0.f,1.f);
  cover=std::clamp(cover+dt*((v.snow>.01&&v.temp<1?v.snow*.009f:0)-.001f-.005f*std::max(0.f,v.temp)),0.f,1.f);
 }
};
// Zero is the live grid (network and cache share a channel). A date
// without an explicit trial uses astronomy only, never today's weather.
constexpr int Grid=0, Astronomy=-1;
struct Input {Sample sample;int channel;};
inline Input select(int trialId,bool date,bool enabled,const Sample& data,long long now){
 if(trialId)return {trial(trialId),trialId};
 if(!date&&enabled&&data.fresh(now))return {data,Grid};
 return {{},Astronomy};
}
struct Playback:Blend {
 int channel=Astronomy;
 Blend from,to;
 float progress=1;
 bool transition()const{return progress<1;}
 // The outgoing picture is read-only. Only destination precipitation can
 // build new deposits. Repeated input starts at the current visible mixture.
 bool advance(Input input,float dt,float seconds,float tau){
  bool change=ready&&input.channel!=channel;
  if(change){
   from=*this;to={};progress=0;
  }
  channel=input.channel;
  if(!transition()){update(input.sample,dt,tau);return false;}
  to.v=input.sample;to.ready=true;to.deposit(dt);
  progress=std::min(1.f,progress+seconds/(channel>0?2.f:4.f));
  if(progress>=.99999f){
   progress=1;static_cast<Blend&>(*this)=to;from=to={};
  }else{
   float k=fade();
   v=from.v;approach(to.v,k);
   wet=from.wet*(1-k)+to.wet*k;
   cover=from.cover*(1-k)+to.cover*k;
  }
  return change;
 }
 float fade()const{return progress*progress*(3-2*progress);}
};
}
