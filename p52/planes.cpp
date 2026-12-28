// Export the actual proxy buffers, prior to window, cloth and chalk compositing.
// Example only. The executable always recomputes them for the current sun.
#include "../src/finish.hpp"
#include <fstream>
#include <cassert>
using namespace june;
using namespace june::light;
int main(){
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{}),out;
 Film f(raw.data(),raw.size()); Atmosphere room(f);
 for(int i=0;i<61;i++)room.frame(f,out,86400.*dateSerial(20270621)+9.5*3600,330,0,meteo::trial(1),.1f);
 assert(room.still.size()==room.projected.size());
 std::ofstream mat("build/master/material.pgm",std::ios::binary);
 mat<<"P5\n"<<W<<" "<<H<<"\n255\n";
 for(auto& p:room.paint)mat.put(static_cast<char>(25*p.mat));
 for(std::string name:{"reflectance","indirect","sun","window"}){
  std::ofstream file("build/master/"+name+".ppm",std::ios::binary);
  file<<"P6\n"<<W<<" "<<H<<"\n255\n";
  for(int i=0;i<N;i++){
   auto base=read(&room.still[i*4]);
   auto ray=read(&room.projected[i*4])-base;
   C colour=name=="reflectance"?room.paint[i].albedo:
            name=="indirect"?base:name=="sun"?ray:read(&out[i*4]);
   uint8_t bgra[4];write(bgra,colour);
   for(int k=2;k>=0;k--)file.put(char(bgra[k]));
  }
 }
}
