#include "core.hpp"
#include "scaler.hpp"
#include "sun.hpp"
#include <ctime>
#include <cstdarg>
#include <fstream>
#include <iterator>
#include <cassert>
#include <cstdio>
using namespace june;
using std::wstring;
Bytes loadFile(const char*p){
 std::ifstream in(p,std::ios::binary);assert(in.good());
 return Bytes(std::istreambuf_iterator<char>(in),{});
}
const uint8_t *ui_pack,*ui_end;
double now(){return 0;}
void gmtime_s(tm*d,time_t*u){gmtime_r(u,d);}
#include "hostglass.hpp"
struct Preferences{int theme=0,motion=1,rate=30,glass=1,fade=1,contrast=0,examTime=-1,startFull=0;};
struct Stub {
 struct Sink {
  bool rc=true;
  void releasePanel(){}
  void refresh(void*,int,int,const std::vector<View>&){}
  void composite(void*,int,int,int,int){}
 } display;
 struct {bool active=false;}stats;
 Bytes picture;Options opt;Preferences pref;
 int w=1440,h=810,lamps=0,bearing=180,previewDate=20270601;
 double stopTime=0,fixedHour=10;
 bool dirty=true,paused=false,full=false;
 int dpi()const{return 96;}
 bool save(Options){return false;}
 void calendar(bool){}
 double instant(double)const{return 86400.*dateSerial(previewDate)-28800+fixedHour*3600;}
}app;
#include "wind.hpp"
int main(int argc,char**argv){
 assert(argc==6||argc==7);if(argc==7)app.opt.scale=atoi(argv[6]);
 auto raw=loadFile(argv[1]);Film f(raw.data(),raw.size());
 auto ui=loadFile(argv[2]);ui_pack=ui.data();ui_end=ui_pack+ui.size();
 auto &pic=app.picture;pic.resize(4*1672*941);
 assert(fread(pic.data(),1,pic.size(),stdin)==pic.size());
 Chalk ink;int n=atoi(argv[3]);ink.build(f,n,app.opt);
 int l=2000,r=0,t=1000,b=0;
 for(auto d:ink.ink){
  int x=(d.p/4)%1672,y=(d.p/4)/1672;
  l=std::min(x,l);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
 }
 fprintf(stderr,"n=%d chalk=[%d,%d..%d,%d] ",n,l,t,r,b);
 assert(l>435&&r<1255&&t>237&&b<504);
 ink.draw(pic,.99f);
 if(atoi(argv[5])){
   int left=424,right=0,top=600,base=0;long area=0;
   int coverage[4]={},pts[][2]={{160,442},{178,495},{185,510},{48,575}};
   for(int i=0;i<f.frames;i++){
    f.seek(i);
    for(int k=0;k<4;k++)if(f.pixels[4*(424*pts[k][1]+pts[k][0])+3]>32)coverage[k]++;
    for(int y=0;y<600;y++)for(int x=0;x<424;x++){
     int k=4*(424*y+x)+3;
     if(f.pixels[k]!=f.base[k]){
      left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);base=std::max(base,y);area++;
     }
    }
   }
   for(int k=0;k<4;k++)fprintf(stderr,"alpha>32(%d,%d)=%d ",pts[k][0],pts[k][1],coverage[k]);
   fprintf(stderr,"P3 frames=%d variable alpha bbox=[%d,%d..%d,%d] changed px*frames=%ld ",f.frames,left,top,right,base,area);
 }
 app.fixedHour=atof(argv[4]);
 if(app.fixedHour>=0){
  bell::ui.go(2);assert(overlay(3,app.instant(3)));auto &v=bell::ui.pixels;
  fprintf(stderr,"panel %dx%d hits=%zu ",bell::ui.W,bell::ui.H,bell::ui.hits.size());
  fwrite(v.data(),4,v.size(),stdout);
 }else fwrite(pic.data(),1,pic.size(),stdout);
 fprintf(stderr,"OK\n");
}
