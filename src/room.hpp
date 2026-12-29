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
 float alt,day,light,rose,gold,night,deep,dusk,stars,lamp,orientation,penetration=0,along=0,down=0,direct=0,season;
 C upper,lower,cloudTop,cloudBase,tint,room,beam,hemi;
 Sky(double utc,float bearing,int lamps,float horizon=0){
  auto s=sun::position(utc);alt=s.alt;dusk=sm(-.5f,.5f,float(s.ha));
  // Dawn is cooler than evening. All phase boundaries are angles.
  day=sm(-3,25,alt);light=sm(-14,9,alt);night=sm(-2,-15,alt);
  rose=sm(-12,-3,alt)*sm(11,-2,alt);gold=sm(-5,5,alt)*sm(33,6,alt);
  stars=sm(-6,-18,alt);season=sm(-20,22,s.dec);
  const double angle=sun::windowAngle(s,bearing)*sun::rad;
  orientation=std::max(0.,cos(angle));
  const double incidence=sun::incidence(s,bearing);
  if(incidence>0&&s.alt>horizon){
   // Trace from each receiver toward the solar disk to intersect the left wall.
   along=-sin(angle)/orientation;
   down=tan(s.alt*sun::rad)/orientation;
   penetration=2.5f/(.0001f+down);
   direct=sm(horizon,horizon+.8f,alt)*sm(0,5,alt)*float(incidence)*(.65f+.35f*sm(0,13,alt));
  }
  float hours=sun::cycle(utc/3600.+sun::zone,24.);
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
  // Only exterior radiance changes after blue hour. Interior illumination
  // and the astronomical day/night schedule stay independent.
  deep=sm(-6,-18,alt);
  upper=mix(upper,C{11,17,30},deep);
  lower=mix(lower,C{40,51,69},deep);
  cloudTop=mix(cloudTop,C{47,57,72},deep);
  cloudBase=mix(cloudBase,C{21,29,46},deep);
  hemi=mix(hemi,C{.166f,.212f,.284f},deep);
  tint=mix(C{251,172,205},C{255,121,91},dusk);
  room=mix(C{.135f,.189f,.359f},C{.366f,.401f,.638f},sm(-18,-4,alt));
  room=mix(room,C{.79f,.75f,.84f},sm(-4,8,alt));
  room=mix(room,C{.974f,.989f,1.013f},day);
  // Cooler diffuse sky in winter, with a continuous transition through spring.
  room=room*mix(C{.965f,.986f,1.035f},C{1.02f,1.01f,.99f},season*light);
  beam=mix(mix(C{1.28f,.60f,.23f},C{1.32f,.47f,.16f},dusk),C{1.0f,.85f,.59f},sm(0,37,alt));
 }
};
enum Mat : uint8_t {Room,Board,Wall,Wood,Floor,Door,Table,Glass,Lamp,Steel};
struct Paint {
 C albedo;
 float rim,fill,glow;
 Mat mat;
};
struct Receiver {int i;float x,z,height,accept;};
struct RoomModel{
 std::vector<Paint> paint;
 std::vector<Receiver> surfaces;
 std::vector<float> leaf;
 RoomModel(const Film& f):paint(N),leaf(512*512){
  // Stationary penumbra in window space. The sampling coordinates follow wind and solar rays.
  for(int j=0;j<512;j++)for(int i=0;i<512;i++){
   float x=i+.81f*j,y=j-.36f*i;
   leaf[j*512+i]=.46f*noise(x*.047f,y*.086f)+.33f*noise(i*.019f,j*.023f)+.21f*noise(x*.15f,y*.33f);
  }
  auto orig=[&](int x,int y){return read(&f.plate[(y*W+x)*4]);};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+x;auto& a=paint[i];auto c=orig(x,y);a.mat=Room;
   float r=c.r,g=c.g,b=c.b;
   float tooth=noise(.27f*x,.27f*y)-.5f;
   float grain=5*tooth+3*(noise(.031f*x,.2f*y)-.5f);
   C white{1,1,1};
   // Registered bounds in the new still life. The lifted page and muted
   // cloth cover would otherwise be classified as bare wood or steel.
   bool journal=y>=822&&y<=905&&x>=1349+.99f*(y-833)&&x<=1468+1.64f*(y-822)&&x<=1564;
   bool lifted=x>=314&&x<=418&&y>=782+(418-x)*.43f&&y<832;
   bool isdesk=journal||lifted||(y>565&&((r-b>20&&g>109&&r>166)||(g>198&&r>213&&b>170)));
   float z=0,X=(x-302)/155.f,h=(695-y)/165.f,k=0;
   float left=expf(-.0018f*x);
   float center=bell((x-839)/590.f,(y-421)/380.f);
   float la=std::min(fabsf(x-545.f),fabsf(x-1127.f));
   a.fill=.15f+.23f*center+.32f*bell(la/305,(y-521)/480.f)+.17f*bell(la/212,(y-791)/310.f);
   a.rim=left*(.44f+.63f*bell(0,(y-370)/268.f));
   a.glow=bell(std::max(0.f,la-96)/52,(y-115)/43.f)*.42f+bell(la/211,(y-120)/118.f)*.29f;
   if(y>=110&&y<=121&&((x>415&&x<675)||(x>995&&x<1254))&&r>202&&g>210)a.mat=Lamp;
   if(x>435&&x<1319&&y>235&&y<506){
    bool flowers=y>431&&x>546&&x<648&&(b>96||(g>r+14&&g>b+18)||(y>483&&x>580&&x<611));
    bool protect=flowers||(y>=462&&y<=475&&x>=745&&r>82&&r>g+14)||(x>478&&x<540&&y>=487);
    if(!protect&&x<944){
     float v=sm(438,445,x)*sm(237,242,y)*sm(923,778,x);
     float d=(noise(.007f*x,.016f*y)-.5f)*7+grain*.32f;
     C slate=C{16,57,65}+white*d+C{6,14,13}*bell((x-442.f)/330,(y-335.f)/182);
     c=mix(c,slate,v);
    }
    a.mat=Board;if(!protect)k=.74f;
    a.fill=.55f+.34f*center;
    a.rim+=.19f*bell((x-431)/304.f,(y-243)/181.f);
   }else if(x>326&&x<1474&&y>=96&&y<229){
    if(x<682&&x>433&&y>153){
     float m=sm(178,198,r)*sm(-51,-26,r-b);
     c=mix(c,orig(633-(x%110),144+y%11),m);
    }
    if(x>429&&x<681){a.mat=Wall;k=.69f;}
   }else if(x>675&&x<1474&&y>518&&y<=638){
    if((x<932||y<578)&&!(x>676&&x<706&&y>578)){
     float m=sm(115,148,r)*sm(-84,-67,r-b);
     c=mix(c,C{137,174,210}+white*(grain*.6f+3*sin(x*.05f)),m);a.mat=Wall;k=.85f;
    }
   }
   if(x>455&&x<676&&y>515&&y<645&&r>115&&r-b>19){
    a.mat=Wood;z=.61f;h=(658-y)/145.f+.14f;k=.87f;
    if(y>533)c=mix(c,C{182,124,94}+white*(grain+9*(noise(x*.2f,y*.003f)-.5f)),sm(112,141,g)*sm(140,187,r));
   }
   if(y>=640&&y<660&&x>701&&x<=933){
    X=3.5f+(x-842)/180.f;z=.34f+(y-640)*.014f;h=.12f;
    a.mat=Wood;k=.79f;
    float edge=sm(692,689,y)*sm(649,655,y);
    if(y>=640&&y<653)c=C{139,89,70}+white*grain;
    else if(y>652&&y<690)c=C{193,132,99}+white*(grain+4*sin(y*.28f)+5*edge);
    else if(y>=696)c=mix(c,C{135,88,75}+white*grain,sm(126,161,r));
   }
   if(y>=660&&x>706-(y-660)*.38&&x<923+(y-660)*.39){
    z=5.84f*(y-660)/(y-473.f);
    X=3.5f+(x-837)/(155.f+(y-660)*.74f);h=0;a.mat=Floor;k=sm(80,142,r)*(1-box(x,819,882,11)*box(y,822,865,10)*sm(204,231,r));
    float m=sm(-66,-38,g-b)*sm(100,146,r);
    c=mix(c,C{145,148,194}+white*(grain+4*sin(x*.034f)-18*bell((x-831)/1.6f,0)),m);
   }else if(isdesk&&!(x>703&&x<=933&&y<711)&&!(x>1519&&y<622)){
    bool book=journal||lifted||(y>=818&&y<=906&&x>=226-1.22f*(y-830)&&x<=491-.53f*(y-822)&&y>=825)
     ||(y>=820&&y<=898&&x>=1346+1.15f*(y-827)&&x<=1466+1.40f*(y-824)&&y>=824)
     ||(y>=632&&y<=657&&x>=1088+1.21f*(y-636)&&x<1154+1.62f*(y-632))
     ||(y>=633&&y<=659&&x>1276&&x<1415)
     ||(y>=690&&y<=735&&x>=1104+.91f*(y-693)&&x<=1170+1.19f*(y-693))
     ||(y>=692&&y<=732&&x>1490&&x<1652);
    a.mat=Table;z=std::max(.64f,1.2f+(y-568)*.015f);
    X=3.48f+(x-836)/(164.f+std::max(0,y-575)*.78f);h=.76f;
    k=sm(113,176,g)*(book?.48f:.95f);
    if(!book){
     float warm=sm(180,228,g)*sm(195,241,r);
     float contrast=std::min(190.f,b)-160;
     C top=C{231,173,137}+white*(grain*.69f+contrast*.25f+3*sin(y*.21f));
     c=mix(c,top,warm*sm(8,21,r-b));
     if(y<814)c=mix(c,C{195,136,103}+white*(grain+5*sin(y*.21f)),sm(79,118,r-b)*sm(130,174,g)*.65f);
    }
    a.fill+=.12f;
   }
   if(x>1472&&x<1525&&y>=453&&y<603){
    C plain=y<516?orig(1487,430):orig(1487,549);
    c=mix(c,plain+white*(grain*.4f-11*sm(1510,1525,x)),sm(1491,1505,x)*sm(455,473,y));k=0;
   }
   if(x>=1525&&y>149-(x-1510)*.49f&&y<631){
    if((x>1563&&y>170-(x-1563)*.41f&&y<235-(x-1563)*.36f)||(x>=1558&&x<1646&&y>308-(x-1558)*.23&&y<414-(x-1558)*.11)){
     a.mat=Glass;k=0;
    }else if(r>b+15){
     a.mat=Door;X=6.92f;z=.2f+(x-1500)*.013f;h=std::max(0.f,(642-y)/178.f);k=.7f;
     float m=sm(81,111,g)*sm(133,179,r);
     c=mix(c,C{158,100,80}+white*(grain+10*(noise(x*.16f,y*.009f)-.5f)),m);
    }
   }
   if(a.mat==Table){
    a.fill+=.23f*bell(la/186,(y-740)/350.f);
    a.rim+=.24f*bell(la/212.f,0);
   }
   if(a.mat==Floor)a.fill+=.27f*bell((x-826)/108.f,(y-820)/179.f);
   if(a.mat==Room&&y>581&&b>r+18&&b>g+7&&r<165)a.mat=Steel;
   a.albedo=c;
   if(k>0&&X>0)surfaces.push_back({i,X,z,h,k});
  }
 }
};
}
