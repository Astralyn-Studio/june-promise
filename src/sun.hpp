#pragma once
#include <cmath>
#include <algorithm>
#include "location.hpp"
// NOAA GML solar calculator equations (Meeus). UTC seconds; geometric altitude.
// Shanghai, level horizon, standard upper limb+refraction event altitude -0.833°.
namespace sun {
constexpr double rad=0.017453292519943295,zone=defaults::utcOffsetHours;
constexpr double zoneSeconds=zone*3600;
inline double lat=defaults::latitude/1e5,lon=defaults::longitude/1e5;
inline double cycle(double x,double range){return x-range*std::floor(x/range);}
struct State {double dec,eot,ha,alt,az;};
inline State position(double utc){
 double T=(utc/86400.-10957.5)/36525.;
 double L=rad*cycle(280.46646+T*(36000.76983+T*.0003032),360);
 double M=rad*(357.52911+T*(35999.05029-.0001537*T));
 double e=.016708634-T*(.000042037+.0000001267*T);
 double C=sin(M)*(1.914602-T*(.004817+.000014*T))+sin(2*M)*(.019993-.000101*T)+.000289*sin(3*M);
 double omega=(125.04-1934.136*T)*rad;
 double lambda=L+rad*(C-.00569-.00478*sin(omega));
 double eps=(23+(26+(21.448-T*(46.815+T*(.00059-.001813*T)))/60.)/60.+.00256*cos(omega))*rad;
 double dec=asin(sin(eps)*sin(lambda)),y=tan(eps/2.); y*=y;
 double eot=4/rad*(y*sin(2*L)-2*e*sin(M)+4*e*y*sin(M)*cos(2*L)-.5*y*y*sin(4*L)-1.25*e*e*sin(2*M));
 double ha=cycle(utc/240.+lon+eot*.25,360)-180;
 double p=lat*rad,H=ha*rad;
 double alt=asin(std::clamp(sin(p)*sin(dec)+cos(p)*cos(dec)*cos(H),-1.,1.));
 double az=cycle(180+atan2(sin(H),cos(H)*sin(p)-tan(dec)*cos(p))/rad,360);
 return {dec/rad,eot,ha,alt/rad,az};
}
inline double midnight(double utc){return floor((utc+zoneSeconds)/86400.)*86400.-zoneSeconds;}
struct Day {
 double begin,transit,rise,set,dawn,dusk,nauticalAM,nauticalPM,astroAM,astroPM,maximum;
 double length()const{return set-rise;}
 explicit Day(double utc){
  begin=midnight(utc);transit=begin+43200;
  for(int i=0;i<4;i++)transit-=position(transit).ha*240;
  maximum=position(transit).alt;
  auto crossing=[&](double edge,bool pm){
   double lo=pm?transit:begin,hi=pm?begin+86400.:transit;
   for(int j=0;j<24;j++){
    double t=(lo+hi)/2;
    if((position(t).alt>edge)==pm)lo=t;else hi=t;
   }
   return (lo+hi)/2;
  };
  rise=crossing(-.833,false);set=crossing(-.833,true);
  dawn=crossing(-6,false);dusk=crossing(-6,true);
  nauticalAM=crossing(-12,false);nauticalPM=crossing(-12,true);
  astroAM=crossing(-18,false);astroPM=crossing(-18,true);
 }
};
inline double windowAngle(const State& s,double bearing){
 return std::remainder(s.az-bearing,360.);
}
inline double incidence(const State& s,double bearing){
 const double angle=windowAngle(s,bearing);
 return s.alt<=0||std::abs(angle)>=90?0:cos(s.alt*rad)*cos(angle*rad);
}
}
