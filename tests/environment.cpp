#include "../src/lighting.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace june;
int main(){
 int n=0;
 for(int day=0;day<181;++day){
  double t=86400.*(dateSerial(20270101)+day)-28800.;
  for(int sec=0;sec<86400;sec+=60){
   auto pos=sun::position(t+sec);
   for(int dir:{0,90,180,270}){
    light::Sky s(t+sec,dir,0);
    assert(s.lamp>=0&&s.lamp<=1&&s.direct>=0&&s.direct<=1);
    if(pos.alt<=0||cos((pos.az-dir)*sun::rad)<=0)assert(s.direct==0);
    ++n;
   }
  }
  light::Sky a(t+86399.99,180,0),b(t+86400.,180,0);
  assert(a.direct==0&&b.direct==0&&a.lamp==b.lamp&&a.room.r==b.room.r);
 }
 std::cout<<n<<" directional samples and 181 midnight boundaries passed.\n";
 std::ifstream file("build/solar.jpf",std::ios::binary|std::ios::ate);
 Bytes raw(file.tellg());file.seekg(0);file.read((char*)raw.data(),raw.size());
 Film f(raw.data(),raw.size());light::Stage stage(f);
 Bytes out;
 auto test=[&](int d,int h,int bearing,int lamp,int frame){
  auto s=stage.render(f,out,86400.*dateSerial(d)-28800.+h*3600.,bearing,lamp,frame);
  if(lamp==1)assert(s.lamp==1);
  if(lamp==2)assert(s.lamp==0);
  auto count=stage.rays.size();
  std::cout<<d<<" hour "<<h<<" bearing "<<bearing<<" lamp "<<s.lamp<<" direct pixels "<<count<<"\n";
  for(auto& r:stage.rays)assert(r.p>=0&&r.p<4*light::N&&r.u>0&&r.u<512&&r.v>0&&r.v<512);
  return count;
 };
 assert(test(20270101,12,180,0,0)>test(20270621,12,180,0,112));
 assert(test(20270321,8,90,0,447)>0);
 assert(!test(20270321,8,270,0,1));
 assert(test(20270321,16,270,0,5)>0);
 assert(!test(20270321,16,90,0,44));
 assert(!test(20270621,23,180,1,449));auto image=out;
 assert(!test(20270621,23,180,2,0));assert(out!=image);
 assert(!test(20270621,23,180,1,449));assert(out==image);
}
