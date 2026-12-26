#pragma once
#include "sun.hpp"
#include "core.hpp"
#include <array>
namespace june::light {
constexpr int W=1672,H=941,N=W*H;
template<typename T> inline T mix(T a,T b,float k){return a+(b-a)*k;}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float sm(float a,float b,float x){float q=sat((x-a)/(b-a));return q*q*(3-2*q);}
inline float box(float x,float a,float b,float feather){return sm(a-feather,a+feather,x)*sm(b+feather,b-feather,x);}
struct C{
 float r,g,b;
 C operator+(C o)const{return {r+o.r,g+o.g,b+o.b};}
 C operator-(C o)const{return {r-o.r,g-o.g,b-o.b};}
 C operator*(float v)const{return {r*v,g*v,b*v};}
 C operator*(C o)const{return {r*o.r,g*o.g,b*o.b};}
};
inline C read(const uint8_t* p){return {float(p[2]),float(p[1]),float(p[0])};}
inline void write(uint8_t* p,C col){
 auto channel=[](float a){return uint8_t(std::clamp(a+.5f,0.f,255.f));};
 p[0]=channel(col.b);p[1]=channel(col.g);p[2]=channel(col.r);p[3]=0;
}
inline float hash(int x,int y){
 uint32_t h=uint32_t(x)*0xc2b2ae35u+uint32_t(y)*0x9e3779b1u;
 h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
 return (h>>8)/16777216.f;
}
inline float noise(float x,float y){
 int xx=int(floorf(x)),yy=int(floorf(y));
 float s=sm(0,1,x-xx),t=sm(0,1,y-yy);
 return mix(mix(hash(xx,yy),hash(xx+1,yy),s),mix(hash(xx,yy+1),hash(xx+1,yy+1),s),t);
}
inline float bell(float x,float y){return expf(-x*x-y*y);}
struct Sky {
 float alt,day,light,rose,gold,night,dusk,stars,lamp,orientation,penetration,along,down,direct,season;
 C upper,lower,cloudTop,cloudBase,tint,room,beam,hemi;
 Sky(double utc,float bearing,int lamps){
  auto s=sun::position(utc);alt=s.alt;dusk=sm(-.5f,.5f,float(s.ha));
  // Dawn is cooler than evening. All phase boundaries are angles.
  day=sm(-3,25,alt);light=sm(-14,9,alt);night=sm(-2,-15,alt);
  rose=sm(-12,-3,alt)*sm(11,-2,alt);gold=sm(-5,5,alt)*sm(33,6,alt);
  stars=sm(-6,-18,alt);season=sm(-21,22,s.dec);
  float facing=cos((s.az-bearing)*sun::rad);
  orientation=std::max(.001f,facing);
  along=-sin((s.az-bearing)*sun::rad)/orientation;
  down=tan(std::max(0.f,alt)*sun::rad)/orientation;
  penetration=2.5f/(.0001f+down);
  direct=sm(0,5,alt)*sm(0,.36f,facing)*(.65f+.35f*sm(0,13,alt));
  float hours=sun::cycle(utc/3600.+8.,24.);
  float occupied=sm(4.4,6.8,hours)*sm(23,20.6,hours);
  lamp=lamps==1?1.f:lamps==2?0.f:sm(5,-5.3f,alt)*(.16f+.84f*occupied);
  float blue=sm(-17,-5,alt);
  upper=mix(C{8,16,57},C{64,94,182},blue);
  upper=mix(upper,C{96,162,236},sm(-5,8,alt));
  upper=mix(upper,C{43,130,246},day);
  lower=mix(C{53,88,155},C{207,164,223},sm(-16,-6,alt));
  lower=mix(lower,mix(C{255,188,168},C{255,137,105},dusk),rose);
  lower=mix(lower,C{255,222,165},gold);lower=mix(lower,C{164,221,255},day);
  cloudTop=mix(C{58,82,140},C{235,178,228},sm(-17,-5,alt));
  cloudTop=mix(cloudTop,C{255,245,204},sm(-6,4,alt));
  cloudTop=mix(cloudTop,C{255,255,255},day);
  cloudBase=mix(C{25,42,94},C{123,99,188},sm(-18,-5,alt));
  cloudBase=mix(cloudBase,C{241,148,163},sm(-6,4,alt));cloudBase=mix(cloudBase,C{174,209,255},day);
  hemi=mix(C{.23f,.33f,.59f},C{1,1,1},light)+C{.2f,.04f,-.09f}*gold;
  tint=mix(C{251,172,205},C{255,121,91},dusk);
  room=mix(C{.135f,.189f,.359f},C{.366f,.401f,.638f},sm(-18,-4,alt));
  room=mix(room,C{.79f,.75f,.84f},sm(-4,8,alt));
  room=mix(room,C{.974f,.989f,1.013f},day);
  beam=mix(mix(C{1.28f,.60f,.23f},C{1.32f,.47f,.16f},dusk),C{1.0f,.85f,.59f},sm(0,37,alt));
 }
};
enum Mat : uint8_t {Room,Board,Wall,Wood,Floor,Door,Table,Glass,Lamp};
struct Paint {
 C albedo;
 float rim,fill,glow;
 Mat mat;
};
struct Receiver {int i;float x,z,height,accept;};
struct RoomModel{
 std::vector<Paint> paint;
 std::vector<Receiver> surfaces;
 std::vector<float> veil,leaf;
 RoomModel(const Film& f):paint(N),veil(424*600),leaf(512*512){
  // Stationary penumbra in window space. The sampling coordinates follow wind and solar rays.
  for(int j=0;j<512;j++)for(int i=0;i<512;i++){
   float x=i+.81f*j,y=j-.36f*i;
   leaf[j*512+i]=.46f*noise(x*.047f,y*.086f)+.33f*noise(i*.019f,j*.023f)+.21f*noise(x*.15f,y*.33f);
  }
  auto orig=[&](int x,int y){return read(&f.plate[(y*W+x)*4]);};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+x;auto& a=paint[i];auto c=orig(x,y);a.mat=Room;
   float r=c.r,g=c.g,b=c.b;
   bool isdesk=y>565&&((r-b>20&&g>109&&r>166)||(g>198&&r>213&&b>170));
   float z=0,X=(x-302)/155.f,h=(695-y)/165.f,k=0;
   float left=expf(-.0018f*x);
   float center=bell((x-839)/590.f,(y-421)/380.f);
   float la=std::min(fabsf(x-545.f),fabsf(x-1127.f));
   a.fill=.15f+.23f*center+.32f*bell(la/305,(y-521)/480.f)+.17f*bell(la/212,(y-791)/310.f);
   a.rim=left*(.44f+.63f*bell(0,(y-370)/268.f));
   a.glow=bell(std::max(0.f,la-96)/52,(y-115)/43.f)*.42f+bell(la/211,(y-120)/118.f)*.29f;
   if(y>=110&&y<=121&&((x>415&&x<675)||(x>995&&x<1254))&&r>202&&g>210)a.mat=Lamp;
   if(x>435&&x<1319&&y>235&&y<506){
    bool flowers=x>=536&&x<=648&&y>431;
    if(!flowers&&x<919&&!(y>=463&&y<=476&&x>518)){
     float stain=sm(-9,6,g-b)*sm(19,50,r);
     c=mix(c,orig(1010+int(69*sin(y*.01+x*.008)),y),stain);
    }
    if(!flowers&&g<211){a.mat=Board;k=.74f;}
    a.fill=.55f+.34f*center;
    a.rim+=.19f*bell((x-431)/304.f,(y-243)/181.f);
   }else if(x>326&&x<1474&&y>=96&&y<229){
    if(x<682&&x>433&&y>153){
     float m=sm(196,229,r)*sm(-32,5,r-b);
     c=mix(c,orig(633-(x%110),144+y%11),m);
    }
    if(x>429&&x<681){a.mat=Wall;k=.69f;}
   }else if(x>675&&x<1474&&y>518&&y<=638){
    if((x<924||y<572)&&!(x>676&&x<704&&y>570)){
     float m=sm(135,212,r)*sm(-71,-5,r-b);
     c=mix(c,orig(1090+x%164,525+(y%41)),m);a.mat=Wall;k=.85f;
    }
   }
   if(x>455&&x<676&&y>515&&y<645&&r>115&&r-b>19){
    a.mat=Wood;z=.61f;h=(658-y)/145.f+.14f;k=.87f;
    c=mix(c,C{186,125,95}+(c-C{240,181,126})*.16f,sm(142,196,g)*sm(185,248,r));
   }
   if(y>=640&&y<711&&x>701&&x<=933){
    X=3.5f+(x-842)/180.f;z=.34f+(y-640)*.014f;h=.12f;
    a.mat=Wood;k=.79f;
    c=mix(c,C{181,120,99}+(c-C{235,183,126})*.17f,sm(153,201,g));
   }
   if(y>=711&&x>704-(y-711)*.44&&x<927+(y-711)*.43){
    z=1.2f+4.1f*(y-711)/(y-460.f);
    X=3.5f+(x-837)/(170.f+(y-710)*.56f);h=0;a.mat=Floor;k=sm(74,145,r);
    float m=sm(-32,12,g-b)*sm(135,208,r);
    c=mix(c,C{142,144,191}+C{1,1,1}*((r-230)*.18f+4*sin(x*.064f)),m);
   }else if(isdesk&&!(x>703&&x<=933&&y<711)&&!(x>1519&&y<622)){
    bool paper=(y>810&&((x>53&&x<465)||(x>1244&&x<1660)))||((x>1110&&x<1260||x>1322&&x<1481)&&y>=635&&y<667);
    if(y>804||y<777){
     a.mat=Table;z=std::max(.64f,1.2f+(y-568)*.015f);
     X=3.48f+(x-836)/(164.f+std::max(0,y-575)*.78f);h=.76f;
     k=sm(113,176,g)*.95f;
     if(!paper){
      float m=sm(172,224,g)*sm(186,251,r);
      c=mix(c,C{218,158,125}+(c-C{246,204,161})*.36f,m*.94f);
     }
     a.fill+=.15f;
    }
   }
   if(x>=1510&&y>149-(x-1510)*.49f&&y<631){
    if((x>1563&&y>170-(x-1563)*.41f&&y<235-(x-1563)*.36f)||(x>=1558&&x<1646&&y>308-(x-1558)*.23&&y<414-(x-1558)*.11)){
     a.mat=Glass;k=0;
    }else if(r>b+15){
     a.mat=Door;X=6.92f;z=.2f+(x-1500)*.013f;h=std::max(0.f,(642-y)/178.f);k=.7f;
     float m=sm(115,188,g)*sm(155,235,r);
     c=mix(c,C{152,97,77}+(c-C{229,159,97})*.26f,m);
    }
   }
   a.albedo=c;
   if(k>0&&X>0)surfaces.push_back({i,X,z,h,k});
  }
 }
};
}
