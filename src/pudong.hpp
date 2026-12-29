#pragma once
#include "lighting.hpp"
#include "glazing.hpp"
namespace june::light {
struct Atmosphere:Stage{
 Glazing pane;
 std::vector<float> safeZone;
 int horizon=0,oldHorizon=-1;
 int slice=0; Bytes nextLight,projected;
 double projectedAt=-1;
 float projectedStrength=0;
 bool projectionDirty=true,wasVisible=false;
 uint64_t revision=0,ambientId=0,geometryId=0;
 bool gpu=false;
 float forces[512][4]{},foliage=0;
 C sunRGB{};
 void backend(bool on){
  if(gpu==on)return;
  gpu=on;projectionDirty=true;reuse=nullptr;++revision;
 }
 const uint8_t* reuse=nullptr;
 // The only writes after the light pass are the clock and the pane.
 void invalidate(){reuse=nullptr;}
 meteo::Playback field;
 // Accumulate in double so a 30 Hz step still advances the canopy after weeks.
 double elapsed=0,paintTime=-10,air=0;
 bool open=true,water=true,flash=false;
 float force=1,level=-1;
 bool needLamp=false;
 Sky pending{0,defaults::bearing,0};
 float pendingCloud=0,pendingBank=0;
 Atmosphere(const Film& f):Stage(f),pane(f),safeZone(N),nextLight(4*N){
  for(int i=0;i<N;i++)safeZone[i]=box(i%W,617,1145,66)*box(i/W,245,464,38);
  // Static reflectance and sky visibility in the fixed camera. Keep the
  // original brushwork. Never use the dusk key as a fixed direct-light pass.
  for(int i=0;i<N;i++){
   auto& m=paint[i];float x=i%W,y=i/W;
   C c=read(&f.plate[4*i]);
   float luma=.25f*c.r+.56f*c.g+.19f*c.b;
   C grey{luma,luma,luma};
   float ao=1;
   if(m.mat==Floor){
    c=mix(c,grey,.59f)*C{.95f,.994f,.965f};
    float aisle=std::abs(x-821)/std::max(1.f,109+.38f*(y-660));
    ao-=.24f*sm(.57f,1.04f,aisle)+.18f*sm(682,660,y);
    m.rim+=.51f*bell((x-758)/112,(y-778)/191);
    m.glow=.095f*bell((x-810)/112,(y-794)/187);
   }else if(m.mat==Board){
    if(c.g>c.r+15&&c.r<58)c=c*C{1.1f,1.06f,.94f}+C{2,0,0};
    ao-=.18f*sm(253,235,y)+.13f*sm(1298,1322,x);
    float fixture=std::min(fabsf(x-545),fabsf(x-1127));
    m.glow+=.235f*bell(fixture/154,(y-226)/121);
   }else if(m.mat==Table||m.mat==Wood||m.mat==Door){
    c=mix(c,grey,.065f)*C{.98f,.975f,.992f};
    m.rim=std::min(1.f,m.rim+.21f*bell((x-340)/425,0));
   }else if(m.mat==Steel){
    c=mix(c,grey,.41f);
    ao-=.10f;
   }else if(m.mat!=Glass&&m.mat!=Lamp){
    c=mix(c,grey,.43f*sm(1,23,c.b-c.r));
    ao-=.14f*bell((x-1474)/36,(y-356)/394)
       +.12f*bell(0,(y-103)/21)*box(x,321,1468,10)
       +.15f*box(x,432,1333,18)*sm(550,517,y)*sm(512,521,y)
       +.11f*box(x,673,940,8)*sm(612,647,y);
   }
   m.albedo=c*ao;
  }
 }
 Sky frame(Film&f,Bytes&out,double utc,int bearing,int lamps,meteo::Sample target,float dt,float tau=22,
           int channel=meteo::Grid,float seconds=-1){
  elapsed+=dt;
  bool moving=field.transition();
  bool changedSource=field.advance({target,channel},dt,seconds<0?dt:seconds,tau);
  if(changedSource)pane.resetWeather(true);
  bool settled=(moving||changedSource)&&!field.transition();
  if(settled){needLamp=false;last=-1e14;}
  auto& w=field.v;
  Sky s(utc,bearing,lamps,horizon);
  float snow=sat(w.snow*.45f),rain=sat(w.rain*.25f);
  float haze=sat(1-w.vis/5100);
  float cloudWave=.49f*sinf(elapsed*.22f)+.34f*sinf(elapsed*.139f+.35f)
                  +.33f*(2*noise(3+elapsed*.11f,9)-1);
  // Clear skies have no rolling cloud bank. Skip sub-code-value changes
  // to the whole room and let the moving canopy provide the movement.
  float density=sat(w.cloud+cloudWave*1.35f*w.cloud*(1-w.cloud)*sm(.08f,.23f,w.cloud));
  float cut=std::max({sm(.08,.94,density),rain,snow,haze});
  float beam=(1-cut)*(1-sm(.80f,.98f,w.cloud))*(1-sm(.1f,1.4f,w.rain));
  float damp=sm(.02f,.87f,w.rain);
  float dark=sat(.48f*w.cloud+.31f*rain+.13f*damp+.25f*w.storm+.14f*haze);
  // A moving cloud bank dims diffuse sky light more slowly than direct sun.
  dark=sat(dark+.21f*(density-w.cloud));
  s.direct*=beam;
  if(dark>.72f)needLamp=true;
  if(dark<.58f)needLamp=false;
  {
   float goal=lamps?s.lamp:std::max(s.lamp,needLamp?s.light*sm(.48f,.97f,dark):0.f);
   if(level<0||std::abs(utc-last)>3600)level=goal;
   float response=std::abs(utc-last)>4?.16f:field.transition()?.42f:1.8f;
   level+=(goal-level)*(1-expf(-dt/response));
   s.lamp=level;
  }
  float pulse=flash?w.storm*sm(.96f,1,noise(.5f*elapsed,17.f))*.12f:0;
  s.room=s.room*C{1-dark*.45f,1-dark*.32f,1-dark*.22f}+C{.09,.11,.12}*(snow*s.day)+C{1,1,1}*pulse;
  s.hemi=s.hemi*C{1-dark*.47f,1-dark*.36f,1-dark*.25f}+C{1,1,1}*pulse;
  s.upper=s.upper+C{145,153,164}*pulse;
  s.lower=s.lower+C{145,153,164}*pulse;
  // Broad sky fill remains visible behind the sun-facing limit and in overcast.
  // The painted dusk key has fixed highlights, so only projected rays add sun patches.
  s.gold*=1-.72f*dark;s.rose*=1-.66f*dark;
  float bank=sm(2300,440,w.vis)*(1-rain);
  s.room=s.room*C{1.f,.985f,.955f}+C{.105,.064,.021}*(bank*s.light);
  s.room=s.room*C{1-.10f*damp,1-.035f*damp,1-.005f*damp};
  // Snow is a cool secondary emitter. Storms extinguish more daylight
  // than showers, but a lit room retains warm local pools around the lamps.
  s.room=s.room*(1-.185f*w.storm*s.light)+C{.073,.107,.132}*(snow*s.light);
  s.hemi=s.hemi*(1-.18f*w.storm*s.light);
  // Blue dawn, amber evening. Indirect sky light arrives even behind the normal.
  s.room=s.room+C{.092f,.016f,-.078f}*(s.gold*(.29f+.71f*s.dusk))
                +C{.12f,.031f,.007f}*(s.rose*s.dusk);
  s.hemi=s.hemi+C{.08f,.015f,-.038f}*(s.rose*s.dusk);
  meter::mark(0);
  float shadow=s.direct;
  // Relight fixed geometry. Low-frequency artist keys guide luminance, never replace edges.
  bool jump=std::abs(utc-last)>4||bearing!=oldBearing||horizon!=oldHorizon;
  oldHorizon=horizon;
  // A time jump or crossing behind a skyline invalidates all old rays at once.
  bool changed=false;
  if(shadow<=0){rays.clear();pending.direct=0;projectionDirty=true;}
  // Sun direction follows wall clock time, not the presentation frame rate.
  // Skip unchanged irradiance in fixed-time previews, including falling rain.
  bool relight=fabsf(s.room.r-pending.room.r)>.0015f||fabsf(s.lamp-pending.lamp)>.0015f||
    fabsf(bank-pendingBank)>.005f||fabsf(w.cloud-pendingCloud)>.004f||lamps!=oldLamps;
  if(jump||std::abs(utc-last)>=1||slice||(relight&&elapsed-paintTime>.20f)||
     (shadow>0&&pending.direct<=0)){
   if(jump||!slice){
    if(jump||utc!=last||(shadow>0&&pending.direct<=0)){
     project(s);++geometryId;
     projectionDirty=true;
    }
    pending=s;pendingBank=bank;pendingCloud=w.cloud;last=utc;oldBearing=bearing;oldLamps=lamps;paintTime=elapsed;
    slice=0;
   }
   // Spend up to eight frames computing the ambient buffer, then swap atomically.
   int parts=jump?1:8,lo=slice*N/parts,hi=(slice+1)*N/parts;
   meter::mark(1);
  const Sky& key=pending;
   float skyFill=sm(-13,18,key.alt)*(1-.33f*pendingCloud);
   float soften=sm(.32f,.99f,pendingCloud)*key.light*(.11f+.12f*pendingBank);
   C windowFill=mix(C{27,31,37},C{31,37,39},pendingCloud)*skyFill
                 +C{39,14,1}*key.gold+C{16,7,19}*key.rose;
   float bulbs=key.lamp;
   const C reflected=mix(C{18,18,13},C{10,16,23},pendingCloud)*skyFill+C{16,10,4}*bulbs;
   const C warm=C{13,7,2}*(key.light*(1-.6f*pendingCloud)+.51f*bulbs);
   const C ambient=key.room*C{.93f,.946f,.942f};
   const C duskFill=C{7,10,15}*(1-key.light);
   pair.pass(hi-lo,[&](int a,int b){
    a+=lo;b+=lo;
    for(int i=a;i<b;i++){
     auto dest=&nextLight[i*4];
     const auto& m=paint[i];C v=m.albedo;
     float safe=safeZone[i];
     C c=v*ambient+duskFill;
     // Window spill and warm return from wood. The chalk panel stays matte.
     C bounce=windowFill*m.rim;
     if(m.mat==Board)c=c+bounce*.39f;
     else if(m.mat==Floor)c=c+bounce*.69f+warm*m.fill+reflected*(m.glow*4.2f);
     else if(m.mat==Table||m.mat==Wood){
      float glaze=sm(108,196,v.g)*sm(243,179,v.b);
      c=c+bounce*.45f+warm*m.fill+reflected*(glaze*m.rim*.65f);
     }
     else if(m.mat==Steel)c=c+bounce*(.10f+.44f*sm(81,160,v.g))+reflected*sm(98,152,v.g);
     else if(m.mat==Wall||m.mat==Room)c=c+bounce*(.17f+v.g*.0025f)+warm*(m.fill*.38f);
     else c=c+bounce*(.17f+v.g*.0025f);
     if(m.mat==Table||m.mat==Floor||m.mat==Wall||m.mat==Room)
      c=mix(c,C{151,162,169},soften*(.49f+.55f*m.rim));
     if(bulbs>0){
      // Two broad fittings. Use the old night painting as a *bounded*
      // modulation of the incident light, never as a per-channel multiplier.
      auto l=read(&f.nightKey[i*4]);
      float wash=.54f+.33f*m.fill+.12f*sat((l.g-52)/122);
      C lit=v*C{1.03f,.91f,.74f}*wash+C{13,14,19};
      if(m.mat==Board)lit=lit*C{.91f,.97f,1.f}+C{1,6,4};
      if(m.mat==Floor)lit=lit*.85f+C{14,9,5}*m.fill;
      lit=lit+C{111,78,36}*m.glow+C{21,11,3}*(m.fill*m.fill);
      if(m.mat==Lamp)lit={255,247,211};
      c=mix(c,lit,bulbs*(1-.51f*key.light)) + C{43,26,9}*(m.glow*bulbs*key.light);
     }
     if(paint[i].mat==Glass){
      float cloud=sm(.25f,.90f,pendingCloud);
      float air=sm(-11,12,v.b-v.g);
      C canopy=v*mix(C{.89f,.74f,.77f},C{.78f,.93f,.91f},key.season)*key.hemi;
      C glass=mix(canopy,mix(key.upper,key.lower,.73f),air*.91f);
      C grey=mix(C{32,46,69},C{161,178,188},key.light);
      grey=mix(grey,C{28,35,46},key.deep);
      c=mix(glass,grey,cloud*(.45f+.55f*air))+C{19,12,6}*bulbs+C{22,15,7}*(bulbs*key.deep);
     }
     if(paint[i].mat==Board)c=c*(1-safe*std::max(0.f,1.f-93.f/std::max(1.f,c.g)));
     write(dest,c);
    }
   });
   if(++slice==parts){still.swap(nextLight);++ambientId;changed=true;slice=0;projectionDirty=true;}
  }
  meter::mark(2);
  air+=dt*(.4f+.19f*w.wind*force);
  // Reuse the slow canopy pass while glazing and the clock keep animating.
  // Never reuse a sunlit frame across a visibility boundary or a time jump.
  bool visible=shadow>0&&!rays.empty();
  if(visible&&(projectionDirty||elapsed-projectedAt>=(pane.economy?.16f:.095f)||fabsf(shadow-projectedStrength)>.025f)){
   if(!gpu&&projectionDirty)projected=still;
   changed=true;
   projectedAt=elapsed;projectedStrength=shadow;projectionDirty=false;
   float slide[512],lift[512],veil[512],wave[512];
   for(int i=0;i<512;i++){
    slide[i]=3.6f*sinf(air+i*.024f)+1.35f*sinf(air*.38f+i*.052f);
    lift[i]=2*cosf(air*.74f+i*.045f);
    veil[i]=1-sm(290,427,i+pane.sway*8)*(.30f+.05f*pane.sway+.09f*sinf(i*.19f+pane.sway));
    wave[i]=1-w.cloud*(.31f+.28f*sinf(i*.024f+elapsed*.22f)+.34f*noise(i*.009f+elapsed*.16f,4));
   }
   if(gpu){
    sunRGB=s.beam*shadow;foliage=.42f+.44f*s.season;
    for(int i=0;i<512;i++){
     forces[i][0]=slide[i];forces[i][1]=lift[i];forces[i][2]=veil[i];forces[i][3]=wave[i];
    }
   }else pair.pass(int(rays.size()),[&](int b,int e){
    for(int j=b;j<e;j++){
     const auto& q=rays[j];
     // Window model bounds put both sample axes in [0, 511].
     float d=dapple(q.u+slide[int(q.v)],q.v+lift[int(q.u)]);
     float transmission=veil[int(q.u)];
     float cloudShade=wave[int((q.u*.014f+q.v*.004f)/.024f)];
     float foliage=.42f+.44f*s.season;
     float k=q.weight*(1-foliage*(1-d))*transmission*cloudShade*shadow;
#if defined(__SSE2__)
     // Four lanes in storage order, preserving the original float operations.
     int word;memcpy(&word,&still[q.p],4);
     auto zero=_mm_setzero_si128();
     auto bytes=_mm_unpacklo_epi8(_mm_cvtsi32_si128(word),zero);
     auto base=_mm_cvtepi32_ps(_mm_unpacklo_epi16(bytes,zero));
     auto gain=_mm_add_ps(_mm_set_ps(0,96,102,56),_mm_mul_ps(base,_mm_set1_ps(.045f)));
     auto beam=_mm_set_ps(0,s.beam.r,s.beam.g,s.beam.b);
     auto room=_mm_sub_ps(_mm_set1_ps(255),base);
     auto head=_mm_min_ps(_mm_set1_ps(1),_mm_mul_ps(room,_mm_set_ps(0,.012f,.011f,.009f)));
     auto light=_mm_mul_ps(_mm_mul_ps(gain,beam),_mm_set1_ps(k));
     auto rgb=_mm_add_ps(base,_mm_mul_ps(light,head));
     auto ints=_mm_cvttps_epi32(_mm_add_ps(rgb,_mm_set1_ps(.5f)));
     word=_mm_cvtsi128_si32(_mm_packus_epi16(_mm_packs_epi32(ints,zero),zero));
     memcpy(&projected[q.p],&word,4);
#else
     auto ptr=&projected[q.p];C c=read(&still[q.p]);
     C incident=(C{96,102,56}+c*.045f)*s.beam*k;
     // Channel headroom keeps highlights on the wood and paper.
     C room=C{255,255,255}-c;
     write(ptr,c+incident*C{sat(room.r*.012f),sat(room.g*.011f),sat(room.b*.009f)});
#endif
    }
   });
  }
  meter::mark(3);
  auto& source=visible&&!gpu?projected:still;
  if(changed||visible!=wasVisible)++revision;
  if(!reuse||reuse!=out.data()||out.size()!=source.size()||changed||visible!=wasVisible){
   out=source;reuse=out.data();wasVisible=visible;
  }else{
   for(int y=0;y<GH;y++)memcpy(&out[4*y*W],&source[4*y*W],4*GW);
   for(int y=146;y<213;y++){
    int i=4*(y*W+1050);
    memcpy(&out[i],&source[i],4*67);
   }
  }
  meter::mark(4);
  pane.draw(out,s,w,dt,elapsed,field.wet,field.cover,force,open,water,bearing,pair,field.fade(),target.rain);
  meter::mark(5);
  hands(out,utc,s);
  return s;
 }
};
}
