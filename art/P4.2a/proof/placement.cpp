#include "core.hpp"
#include <cmath>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cassert>
using namespace june;
int main(int argc,char**v){
 std::ifstream in(v[1],std::ios::binary);Bytes raw(std::istreambuf_iterator<char>(in),{});
 Film f(raw.data(),raw.size()); Chalk a;
 Bytes plate(1672*941*4);assert(fread(plate.data(),1,plate.size(),stdin)==plate.size());
 float u[256];for(int i=0;i<256;i++)u[i]=i<=10?i/3294.6:pow((i/255.+.055)/1.055,2.4);
 auto luminance=[&](Bytes&img,int i){return .05f+.2126f*u[img[i+2]]+.7152f*u[img[i+1]]+.0722f*u[img[i]];};
 for(int s:{100,96,92,88,84})for(int y:{-6,0,6}){
  Options o;o.scale=s;o.dy=y;a.build(f,128,o);Bytes out=plate;a.draw(out,.99f);
  std::vector<float> ratios;
  for(auto d:a.ink)if(d.a>=.92)ratios.push_back(luminance(out,d.p)/luminance(plate,d.p));
  std::sort(ratios.begin(),ratios.end());
  printf("%d %d %.2f %.2f %.2f\n",s,y,ratios[0],ratios[ratios.size()/20],ratios[ratios.size()/2]);
 }
}
