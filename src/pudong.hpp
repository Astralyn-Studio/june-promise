#pragma once
#include "lighting.hpp"
#include "glazing.hpp"
namespace june::light {
struct Atmosphere:Stage{
 Glazing pane;
 std::vector<float> safeZone;
 int slice=0; Bytes nextLight;
 meteo::Blend field;
 float elapsed=0,paintTime=-10,air=0;
 bool open=true,water=true,flash=false;
 float force=1;
 Atmosphere(const Film& f):Stage(f),pane(f),safeZone(N),nextLight(4*N){
  for(int i=0;i<N;i++)safeZone[i]=box(i%W,617,1145,66)*box(i/W,245,464,38);
  for(int i=0;i<N;i++)paint[i].albedo=read(&f.plate[4*i]);
 }
 Sky frame(Film&f,Bytes&out,double utc,int bearing,int lamps,meteo::Sample target,float dt,float tau=22){
  elapsed+=dt;field.update(target,dt,tau);auto& w=field.v;
  Sky s(utc,bearing,lamps);
  float snow=sat(w.snow*.45f),rain=sat(w.rain*.25f);
  float haze=sat(1-w.vis/5100);
  float density=sat(w.cloud+.07f*sinf(elapsed*.22f)*w.cloud+.09f*sinf(elapsed*.117f)*w.cloud);
  float cut=std::max({sm(.08,.94,density),rain,snow,haze});
  float beam=1-cut;
  float dark=sat(.50f*w.cloud+.38f*rain+.25f*w.storm+.14f*haze);
  float gold=s.gold*beam;
  s.direct*=beam;
  if(!lamps)s.lamp=std::max(s.lamp,s.light*sm(.54f,.91f,dark));
  float pulse=flash?w.storm*sm(.96f,1,noise(.5f*elapsed,17.f))*.12f:0;
  s.room=s.room*C{1-dark*.45f,1-dark*.32f,1-dark*.22f}+C{.09,.11,.12}*(snow*s.day)+C{1,1,1}*pulse;
  s.hemi=s.hemi*(1-dark*.3f);
  s.gold=gold;s.rose*=beam;
  float shadow=s.direct;
  // Relight fixed geometry. Low-frequency artist keys guide luminance, never replace edges.
  bool jump=std::abs(utc-last)>4||bearing!=oldBearing||lamps!=oldLamps;
  if(jump||std::abs(utc-last)>=1||slice||elapsed-paintTime>.42f){
   if(jump||!slice){
    project(s);last=utc;oldBearing=bearing;oldLamps=lamps;paintTime=elapsed;
    slice=0;
   }
   // Spend up to eight frames computing the ambient buffer, then swap atomically.
   int parts=jump?1:8,lo=slice*N/parts,hi=(slice+1)*N/parts;
   float twilight=sat(gold*1.26f)*sm(0,.27f,s.orientation)*sm(27,6,s.alt)*sm(-7,2,s.alt);
   float bulbs=lamps==2?0:s.lamp;
   pair.pass(hi-lo,[&](int a,int b){
    a+=lo;b+=lo;
    for(int i=a;i<b;i++){
     int y=i/W;
     auto dest=&nextLight[i*4];auto v=paint[i].albedo;
     auto c=v*s.room+C{5,8,14}*(1-s.light);
     float safe=safeZone[i];
     if(twilight>0){
      auto hue=read(&f.goldKey[i*4])*(1.f/104);
      c=mix(c,v*hue,twilight*(.87f-.43f*safe));
     }
     if(bulbs>0){
      auto l=read(&f.nightKey[i*4])*(1.f/104);
      C lit=v*l;
      lit=lit*(1-.28f*safe);
      if(y>575&&paint[i].mat==Table)lit=lit+C{12,11,8}*(field.wet*paint[i].fill);
      if(paint[i].mat==Lamp)lit={255,244,210};
      c=mix(c,lit,bulbs*(.97f-.32f*s.light));
     }
     if(paint[i].mat==Glass)c=v*s.hemi+C{20,7,2}*gold;
     if(paint[i].mat==Board)c=c*(1-safe*std::max(0.f,1.f-93.f/std::max(1.f,c.g)));
     write(dest,c);
    }
   });
   if(++slice==parts){still.swap(nextLight);slice=0;}
  }
  out=still;
  air+=dt*(.4f+.19f*w.wind*force);
  if(shadow>0)pair.pass(int(rays.size()),[&](int b,int e){
   for(int j=b;j<e;j++){
    auto q=rays[j];int pixel=q.p/4;
    float d=dapple(q.u+4*sinf(air+q.v*.024f),q.v+2*cosf(air*.74f+q.u*.045f));
    float k=q.weight*(.22f+.62f*d);
    auto ptr=&out[q.p];C c=read(ptr);
    if(paint[pixel].mat==Board)k*=1-.72f*box(pixel%W,617,1145,66);
    write(ptr,c+(C{61,48,29}+c*.05f)*s.beam*k);
   }
  });
  pane.draw(out,s,w,dt,elapsed,field.wet,field.cover,force,open,water,bearing);
  hands(out,utc,s);
  return s;
 }
};
}
