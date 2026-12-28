#pragma once
#include "lighting.hpp"
#include "glazing.hpp"
namespace june::light {
struct Atmosphere:Stage{
 Glazing pane;
 std::vector<float> safeZone;
 int horizon=0,oldHorizon=-1;
 int slice=0; Bytes nextLight,projected;
 float projectedAt=-1,projectedStrength=0;
 bool projectionDirty=true;
 meteo::Blend field;
 float elapsed=0,paintTime=-10,air=0;
 bool open=true,water=true,flash=false;
 float force=1,level=-1;
 bool needLamp=false;
 Sky pending{0,defaults::bearing,0};
 float pendingWet=0,pendingCloud=0;
 Atmosphere(const Film& f):Stage(f),pane(f),safeZone(N),nextLight(4*N){
  for(int i=0;i<N;i++)safeZone[i]=box(i%W,617,1145,66)*box(i/W,245,464,38);
  for(int i=0;i<N;i++)paint[i].albedo=read(&f.plate[4*i]);
 }
 Sky frame(Film&f,Bytes&out,double utc,int bearing,int lamps,meteo::Sample target,float dt,float tau=22){
  elapsed+=dt;field.update(target,dt,tau);auto& w=field.v;
  Sky s(utc,bearing,lamps,horizon);
  float snow=sat(w.snow*.45f),rain=sat(w.rain*.25f);
  float haze=sat(1-w.vis/5100);
  float cloudWave=.7f*sinf(elapsed*.27f)+.3f*sinf(elapsed*.139f+.35f);
  float density=sat(w.cloud+cloudWave*.84f*w.cloud*(1-w.cloud));
  float cut=std::max({sm(.08,.94,density),rain,snow,haze});
  float beam=(1-cut)*(1-sm(.80f,.98f,w.cloud))*(1-sm(.1f,1.4f,w.rain));
  float dark=sat(.50f*w.cloud+.38f*rain+.25f*w.storm+.14f*haze);
  s.direct*=beam;
  if(dark>.72f)needLamp=true;
  if(dark<.58f)needLamp=false;
  if(!lamps){
   float goal=std::max(s.lamp,needLamp?s.light*sm(.48f,.97f,dark):0.f);
   if(level<0||std::abs(utc-last)>3600)level=goal;
   level+=(goal-level)*(1-expf(-dt/1.8f));
   s.lamp=level;
  }else level=s.lamp;
  float pulse=flash?w.storm*sm(.96f,1,noise(.5f*elapsed,17.f))*.12f:0;
  s.room=s.room*C{1-dark*.45f,1-dark*.32f,1-dark*.22f}+C{.09,.11,.12}*(snow*s.day)+C{1,1,1}*pulse;
  s.hemi=s.hemi*C{1-dark*.47f,1-dark*.36f,1-dark*.25f}+C{1,1,1}*pulse;
  s.upper=s.upper+C{145,153,164}*pulse;
  s.lower=s.lower+C{145,153,164}*pulse;
  // Broad sky fill remains visible behind the sun-facing limit and in overcast.
  // The painted dusk key has fixed highlights, so only projected rays add sun patches.
  s.gold*=1-.72f*dark;s.rose*=1-.66f*dark;
  float shadow=s.direct;
  // Relight fixed geometry. Low-frequency artist keys guide luminance, never replace edges.
  bool jump=std::abs(utc-last)>4||bearing!=oldBearing||lamps!=oldLamps||horizon!=oldHorizon;
  oldHorizon=horizon;
  // A time jump or crossing behind a skyline invalidates all old rays at once.
  if(shadow<=0){rays.clear();projectionDirty=true;}
  if(jump||std::abs(utc-last)>=1||slice||elapsed-paintTime>.42f){
   if(jump||!slice){
    if(jump||utc!=last||(shadow>0&&pending.direct<=0)){
     project(s);
     projectionDirty=true;
    }
    pending=s;pendingWet=field.wet;pendingCloud=w.cloud;last=utc;oldBearing=bearing;oldLamps=lamps;paintTime=elapsed;
    slice=0;
   }
   // Spend up to eight frames computing the ambient buffer, then swap atomically.
   int parts=jump?1:8,lo=slice*N/parts,hi=(slice+1)*N/parts;
   const Sky& key=pending;
   const float skyFill=sm(-12,23,key.alt)*(1-.46f*pendingCloud);
   const float soften=sm(.48f,1,pendingCloud)*key.day*.12f;
   const C windowFill=mix(C{12,18,28},C{21,23,28},pendingCloud);
   float bulbs=lamps==2?0:key.lamp;
   pair.pass(hi-lo,[&](int a,int b){
    a+=lo;b+=lo;
    for(int i=a;i<b;i++){
     int y=i/W;
     auto dest=&nextLight[i*4];auto v=paint[i].albedo;
     auto c=v*key.room+C{5,8,14}*(1-key.light);
     const auto& material=paint[i];
     float safe=safeZone[i];
     if(material.mat==Table||material.mat==Floor||material.mat==Wall)
      c=mix(c,C{133,151,173},soften*(.5f+material.rim));
     float bounce=material.rim*skyFill;
     c=c+windowFill*bounce+C{14,5,0}*(key.gold*bounce);
     if(material.mat==Floor)c=c+C{12,18,30}*(.7f*bounce+key.light*.16f);
     if(bulbs>0){
      auto l=read(&f.nightKey[i*4])*(1.f/104);
      C lit=v*l;
      lit=lit*(1-.28f*safe);
      if(y>575&&paint[i].mat==Table)lit=lit+C{12,11,8}*(pendingWet*paint[i].fill);
      lit=lit+C{35,23,10}*(material.glow+.27f*material.fill);
      if(material.mat==Lamp)lit={255,244,210};
      c=mix(c,lit,bulbs*(.97f-.32f*key.light));
     }
     if(paint[i].mat==Glass){
      float cloud=sm(.25f,.97f,pendingCloud);
      C glass=mix(v,C{154,172,182},cloud*(v.b>v.g?.96f:.29f));
      c=glass*key.hemi+C{20,7,2}*key.gold;
     }
     if(paint[i].mat==Board)c=c*(1-safe*std::max(0.f,1.f-93.f/std::max(1.f,c.g)));
     write(dest,c);
    }
   });
   if(++slice==parts){still.swap(nextLight);slice=0;projectionDirty=true;}
  }
  air+=dt*(.4f+.19f*w.wind*force);
  // Reuse the slow canopy pass while glazing and the clock keep animating.
  // Never reuse a sunlit frame across a visibility boundary or a time jump.
  bool visible=shadow>0&&!rays.empty();
  if(visible&&(projectionDirty||elapsed-projectedAt>=.12f||fabsf(shadow-projectedStrength)>.025f)){
   projected=still;
   projectedAt=elapsed;projectedStrength=shadow;projectionDirty=false;
   float slide[512],lift[512],veil[512],wave[512];
   for(int i=0;i<512;i++){
    slide[i]=4*sinf(air+i*.024f);
    lift[i]=2*cosf(air*.74f+i*.045f);
    veil[i]=1-sm(305,424,i)*(.26f+.065f*pane.sway+.075f*sinf(i*.19f+pane.sway));
    wave[i]=1-w.cloud*(.38f+.34f*sinf(i*.024f+elapsed*.22f));
   }
   pair.pass(int(rays.size()),[&](int b,int e){
    for(int j=b;j<e;j++){
     auto q=rays[j];int pixel=q.p/4;
     // Window model bounds put both sample axes in [0, 511].
     float d=dapple(q.u+slide[int(q.v)],q.v+lift[int(q.u)]);
     float transmission=veil[int(q.u)];
     float cloudShade=wave[int((q.u*.014f+q.v*.004f)/.024f)];
     float foliage=.49f+.35f*s.season;
     float k=q.weight*(1-foliage*(1-d))*transmission*cloudShade*shadow;
     auto ptr=&projected[q.p];C c=read(ptr);
     if(paint[pixel].mat==Board)k*=1-.72f*box(pixel%W,617,1145,66);
     if(paint[pixel].mat==Floor)k*=1.29f;
     C incident=(C{78,64,45}+c*.06f)*s.beam*k;
     // Channel headroom keeps highlights on the wood and paper.
     C room=C{255,255,255}-c;
     write(ptr,c+incident*C{sat(room.r*.009f),sat(room.g*.009f),sat(room.b*.009f)});
    }
   });
  }
  out=visible?projected:still;
  pane.draw(out,s,w,dt,elapsed,field.wet,field.cover,force,open,water,bearing);
  hands(out,utc,s);
  return s;
 }
};
}
