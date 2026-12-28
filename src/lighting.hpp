#pragma once
#include "room.hpp"
#include "parallel.hpp"
#include "clock.hpp"
namespace june::light {constexpr double tau=6.283185307179586; inline float smooth(float a,float b,float x){float f=std::clamp((x-a)/(b-a),0.f,1.f);return f*f*(3-2*f);} using std::sin;}
namespace june::light {
#include "../upstream/render-engine/wind.h"
}
namespace june::light {
inline float openPane(float x,float y){
 float t=40.f+.46f*x,bar=123.5f+.379f*x;
 float bot=540.f-.10f*x;
 return sm(t,t+2,y)*sm(bot,bot-3,y)*sm(14.f,17.f,fabsf(y-bar))*sm(7,10,fabsf(x-127))*sm(6,9,fabsf(x-208))*sm(284,281,x);
}
struct Project {int p;float weight;float u,v;};
struct Stage:RoomModel{
 Bytes still;
 std::vector<Project> rays;
 double last=-1e14;
 int oldBearing=-1,oldLamps=-1;
 JunePair pair;
 int plateau=-1;
 float prevLamp=-1;
 std::vector<float> pane;
 struct Spark {int x,y;float k;};
 std::vector<Spark> stars;
 Stage(const Film& f):RoomModel(f),still(4*N),pane(424*600){
  dynamics();
  for(int y=0;y<600;y++)for(int x=0;x<424;x++)pane[y*424+x]=openPane(x,y);
  for(int i=0;i<122;i++)stars.push_back({int(5+hash(i,7)*269),int(57+hash(i,8)*281),hash(i,9)});
 }
 void bake(const Sky& s){
  C bounce=C{.42f,.15f,.01f}*s.gold+C{.29f,.055f,.08f}*s.rose+C{.10f,.19f,.32f}*s.night;
  C lamp=C{.825f,.647f,.354f}*s.lamp;
  int kind=s.alt>=33?1:s.alt<=-18?2:0;
  if(kind==0||kind!=plateau||s.lamp!=prevLamp)pair.pass(N,[&](int a0,int a1){
  for(int i=a0;i<a1;i++){
   auto& a=paint[i];auto c=a.albedo;
   C color=c*(s.room+bounce*a.rim+lamp*a.fill)+C{4,8,17}*(1-s.light);
   color=color+C{255,179,94}*(a.glow*s.lamp);
   if(a.mat==Lamp)color=mix(C{69,89,133},C{255,246,222},std::max(s.light,s.lamp));
   if(a.mat==Board)color=color+C{0,8,11}*(1-s.day)+C{8,11,7}*s.lamp;
   if(a.mat==Floor)color=color+C{10,16,29}*(1-s.day);
   if(a.mat==Glass)color=c*s.hemi+C{39,15,8}*s.rose;
   // Sky irradiance and specular paint are separate from the direct-sun pass.
   float paper=sm(174,242,c.r);
   if(a.mat==Table||a.mat==Wood){
    color=color+C{15,15,18}*(s.day*paper*a.rim)+C{22,14,5}*(s.lamp*sm(168,203,c.g)*a.fill);
   }
   if(a.mat==Glass)color=color+C{8,19,32}*(1-s.light);
   color=color+C{18,12,5}*(s.gold*a.rim)+C{18,6,13}*(s.rose*a.rim);
   write(&still[4*i],color);
  }
  });
  plateau=kind;prevLamp=s.lamp;
  project(s);
 }
 void project(const Sky& s){
  rays.clear();
  if(s.direct>0)for(auto q:surfaces){
   // x is distance into the classroom, z runs along the window wall.
   // A ray only lights a receiver if its wall intersection passes through glazing.
   float u=q.z+q.x*s.along,v=q.height+q.x*s.down;
   if(u<-.04f||u>8.7f||v<.8f||v>3.6f)continue;
   // Project the solar disc and add a small allowance for rough receivers.
   float soft=.014f+.0085f*q.x/std::max(.36f,s.orientation);
   float open=box(v,.94f,3.34f,soft)*box(u,.23f,8.22f,soft);
   float pane=std::abs(u-1.36f*roundf(u/1.36f));
   open*=sm(.042f-soft,.042f+soft,pane)*sm(.056f-soft,.056f+soft,abs(v-2.56f));
   if(open<.001f)continue;
   // Recessed glazing, stile and lower sash. No shadow texture is
   // painted into the frame when the sun leaves the opening.
   float screen=(1-.36f*sm(6.4f,8.1f,u))*(1-.41f*box(v,1.00f,1.09f,soft));
   if(paint[q.i].mat==Floor||paint[q.i].mat==Table)
    screen*=.5f+.66f*sm(0,.54f,s.down);
   float weight=q.accept*open*screen;
   switch(paint[q.i].mat){
    case Board:weight*=1-.72f*box(q.i%W,617,1145,66);break;
    case Table:weight*=1.28f;break;
    case Floor:weight*=1.36f;break;
    default:break;
   }
   rays.push_back({4*q.i,weight,u*50.f+31,v*81.f+73});
  }
 }
 float dapple(float u,float v)const{
  int x=std::clamp(int(u),0,510),y=std::clamp(int(v),0,510);
  auto a=&leaf[y*512+x];float fx=sat(u-x),fy=sat(v-y);
  float f=mix(mix(a[0],a[1],fx),mix(a[512],a[513],fx),fy);
  return .105f+.895f*sm(.481f,.612f,f);
 }
 void animate(const Film& f,const Sky& s,Bytes& out,float theta){
  Wind w(theta);
  pair.pass(600,[&](int first,int end){
  for(int y=first;y<end;y++){
   float depth=sm(78,375,y);
   C sky=mix(s.upper,s.lower,depth);
   float h=sm(374,316,y);
   float campus=sm(386,410,y)*sm(494,463,y);
   int row=std::clamp((y-412)/22,0,3);
   for(int x=0;x<424;x++){
    int j=y*424+x,i=y*W+x;
    auto px=&f.pixels[j*4];float a=px[3]/255.f,g=pane[j];
    C c=read(px);
    C room=read(&still[4*i]);
    if(x>326&&y>246&&y<516&&a==0)room=room+(c-paint[i].albedo)*s.hemi;
    if(g>0){
     float greens=sm(-9,28,c.g-c.b);
     float cover=sm(85,212,c.r)*sm(-15,6,c.b-c.r);
     float cl=sm(182,253,c.r);
     C cumulus=mix(s.cloudBase,s.cloudTop,cl)+C{.49f,.44f,.46f}*(c.r-216);
     C air=mix(sky+C{.36f,.38f,.47f}*(c.r-70),cumulus,cover);
     air=mix(air,c,s.day*.81f);
     C land=c*s.hemi+C{29,9,15}*(1-s.day);
     if(y>=399&&x>160&&x<276&&campus>0&&greens<.2f){
      int col=(x-161)/11;
      float lit=sm(.41f,.57f,hash(col,row+36))*campus*sm(151,104,c.r);
      land=mix(land,C{255,183,96},lit*sm(-2,-13,s.alt));
     }
     C leaves=mix(c*C{.11f,.18f,.26f}+C{2,12,31},c*C{.88f+.28f*s.season,.925f+.08f*s.season,.90f},s.light);
     leaves=leaves+C{31,6,3}*s.gold+C{18,7,14}*s.rose;
     C ext=mix(mix(land,air,h),leaves,greens);
     ext=ext+C{16,3,1}*(s.gold*depth);
     room=mix(room,ext,g);
    }
    if(a>.001f){
     // Use the painted folds, suppress their fixed warm patches in blue hour.
     float fold=sm(178,250,c.r);
     C gauze=c*(s.room+bias(s,fold))+C{10,13,32}*(1-s.light);
     gauze=gauze+C{42,21,15}*(s.lamp*sm(92,374,x));
     room=mix(room,gauze,sm(.006f,.73f,a));
    }
    write(&out[4*i],room);
   }
  }
  });
  if(s.stars>.001f)for(auto star:stars){
   int x=star.x,y=star.y,j=y*424+x,i=y*W+x;
   auto px=&f.pixels[j*4];
   float alpha=pane[j]*s.stars*(1-px[3]/255.f)*sm(153,70,px[2])*sm(4,30,px[0]-float(px[1]));
   float shine=alpha*(.24f+.61f*star.k+.11f*sin(3*theta+star.x));
   if(shine>0)for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++){
    auto p=&out[(i+v*W+u)*4];write(p,read(p)+C{226,224,196}*(shine*(u||v?.19f*bell(u/1.7f,v/1.7f):1.f)));
   }
  }
  float sw[512],up[512];
  for(int i=0;i<512;i++){
   sw[i]=w.force*4.2f+1.82f*sinf(i*.039f+theta*2)+1.34f*sinf(4*theta-i*.074f);
   up[i]=1.22f*sinf(theta*3+i*.054f)+w.force*1.46f;
  }
  pair.pass(int(rays.size()),[&](int first,int end){
  for(int j=first;j<end;j++){
   auto& a=rays[j];
   float light=dapple(a.u+sw[int(a.v)],a.v+up[int(a.u)])*a.weight*s.direct;
   auto ptr=&out[a.p];C c=read(ptr);
   C gain=C{78,73,52}+c*.17f;
   if(paint[a.p/4].mat==Board)gain={151,129,34};
   write(ptr,c+gain*s.beam*light);
  }
  });
  if(s.direct>.01f)for(int n=0;n<34;n++){
   float e=n*13.177f,x=92+fmod(n*71.821,674.)+11*sin(theta+e)+3*w.b+8*w.force;
   float y=54+fmod(n*43.7,326.)+.42f*x+10*cos(theta+e)+3.2f*sin(2*theta+.6f*e);
   if(x>620&&y<469)continue;
   float opacity=(.18f+.13f*sinf(2*theta-e))*s.direct*sm(630.f+190.f*s.penetration,80,x);
   for(int v=int(y)-2;v<y+3;v++)for(int u=int(x)-2;u<x+3;u++){
    auto p=&out[4*(v*W+u)];write(p,mix(read(p),C{255,240,202},opacity*bell(u-x,v-y)));
   }
  }
 }
 static C bias(const Sky& s,float fold){
  return C{.098f,.09f,.094f}*(1-s.light)+C{.10f,.03f,-.08f}*s.gold+
   C{.218f,.048f,.035f}*s.rose+C{.038f,.032f,.014f}*fold;
 }
 Sky render(Film& f,Bytes& out,double utc,int bearing,int lamps,int n){
  Sky s(utc,bearing,lamps);
  if(std::abs(utc-last)>=1.||bearing!=oldBearing||lamps!=oldLamps){
   bake(s);last=utc;oldBearing=bearing;oldLamps=lamps;
  }
  f.seek(n);out=still;animate(f,s,out,n*6.28318530718f/f.frames);
  hands(out,utc,s);return s;
 }
};
}
