#include "../src/sun.hpp"
#include "../src/core.hpp"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv){
 if(argc!=3)return 2;
 sun::lat=std::stod(argv[1]);
 sun::lon=std::stod(argv[2]);
 for(int i=0;i<365;i++){
  double t=(june::dateSerial(20270101)+i)*86400.-sun::zoneSeconds;
  sun::Day d(t);
  printf("%.3f %.3f %.3f %.3f",d.rise,d.set,d.dawn,d.dusk);
  for(int h=0;h<24;h++){
   auto p=sun::position(t+h*3600);
   printf(" %.7f %.7f",p.alt,p.az);
  }
  puts("");
 }
}
