// Export the very same receiver/material masks used by the renderer.
#include "../src/finish.hpp"
#include <fstream>
#include <cassert>
using namespace june;
using namespace june::light;
int main(){
 std::ifstream in("build/pudong.bin",std::ios::binary);
 Bytes raw(std::istreambuf_iterator<char>(in),{});
 Film f(raw.data(),raw.size());Atmosphere stage(f);
 auto exportMask=[](std::string name,const Bytes &v,int w,int h){
  assert(int(v.size())==w*h);
  std::ofstream out("build/p54/"+name+".pgm",std::ios::binary);
  out<<"P5\n"<<w<<" "<<h<<"\n255\n";
  out.write((const char*)v.data(),v.size());assert(out);
 };
 auto &g=stage.pane;
 Bytes material(N),receiver(N),light(N),building(GW*GH);
 for(int i=0;i<N;i++)material[i]=25*int(stage.paint[i].mat);
 for(auto q:stage.surfaces)receiver[q.i]=uint8_t(sat(q.accept)*255);
 auto pane=[&](std::string name,Bytes v){for(auto &k:v)k=k?255:0;exportMask(name,v,GW,GH);};
 for(int i=0;i<GW*GH;i++)building[i]=g.mask[i]&&!g.leafEdge[i]&&!g.sky[i];
 exportMask("materials",material,W,H);exportMask("receiver",receiver,W,H);
 pane("foliage",g.leafEdge);pane("sky",g.sky);pane("glass",g.mask);pane("landscape",building);
 Sky s(86400.*dateSerial(20270621)+9.5*3600,330,0);stage.project(s);
 for(auto q:stage.rays)light[q.p/4]=uint8_t(sat(q.weight)*255);
 exportMask("direct-0621-1730",light,W,H);
 assert(!stage.rays.empty());
}
