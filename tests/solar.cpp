#include "../src/sun.hpp"
#include <cstdio>
#include <cassert>
int main(){
 for(int d=-366;d<366*8;d++){
  double t=1798732800.+d*86400.;
  sun::Day a(t+40000);
  assert(a.astroAM<a.nauticalAM&&a.nauticalAM<a.dawn&&a.dawn<a.rise&&a.rise<a.transit&&a.transit<a.set&&a.set<a.dusk&&a.dusk<a.nauticalPM&&a.nauticalPM<a.astroPM);
  for(int i=0;i<24;i++){
   auto s=sun::position(t+i*3600.);
   assert(sun::incidence(s,s.az+180)==0);
   if(s.alt<0)assert(sun::incidence(s,s.az)==0);
  }
  if((d<0&&d!=-6)||d>=365)continue;
  printf("%d",d);
  for(double stamp:{a.astroAM,a.nauticalAM,a.dawn,a.rise,a.transit,a.set,a.dusk,a.nauticalPM,a.astroPM})printf(",%.5f",(stamp-a.begin)/60.);
  printf(",%.5f,%.5f",a.maximum,a.length()/3600.);
  for(int h:{6,9,12,15,18}){
   auto s=sun::position(a.begin+h*3600.);
   printf(",%.6f,%.6f",s.alt,s.az);
  }
  puts("");
 }
}
