#pragma once
#include "weather.hpp"
namespace june::light {
constexpr int GW=384,GH=576;
inline bool glassAt(int x,int y){
 if(x<0||x>298||y<13+.465f*x||y>540-.107f*x)return false;
 return !(x>=3&&x<=21)&&!(x>=117&&x<=134)&&!(x>=258&&x<=272&&y>229)
  &&fabsf(y-124-.371f*x)>8.8f;
}
// Water is stored in coordinates of the pane, never in room coordinates.
struct Drop{float x,y,r,v=0;};
struct Glazing{
 const Bytes& window;
 bool nativeCloth=false;
 float offsetX[GH]{},offsetY[GH]{},twist[GH]{};
 float breeze=0,curl=0,curlV=0;
 // Advect independent bands of cloud pigment through a wrapping tile.
 // Crossfade the borders so the period does not cause a visible jump.
 std::vector<float> clouds;
 C fabric{};
 unsigned merges=0;
 bool paneWet(int x,int y,bool open)const{
  // The narrow vent to the right of the casement is open to the air.
  return glassAt(x,y)&&!(open&&x>=273&&y>=237);
 }
 Bytes mask,sky,leafEdge;
 std::vector<float> reflection=std::vector<float>(GW*GH);
 std::vector<float> edgeBlend=std::vector<float>(GW*GH);
 std::vector<float> veil,dew;
 std::vector<Drop> drops,fadingDrops;
 std::vector<float> fadingDew;
 float residue=0;
 bool trails=false;
 // Cache opaque trim and stationary scenery only, before rain and cloth.
 // Match every lighting/weather input exactly, never a quantized time.
 Bytes stationary=Bytes(GW*GH*4);
 std::array<float,33> lastLight{};
 bool cached=false;
 void resetWeather(bool fade){
  fadingDrops.clear();fadingDew.clear();
  if(fade){
   fadingDrops.swap(drops);
   if(std::any_of(dew.begin(),dew.end(),[](float a){return a>0;}))fadingDew=dew;
  }
  drops.clear();credit=0;merges=0;residue=fade?1:0;
  trails=false;std::fill(dew.begin(),dew.end(),0);
  seed=48721;
  for(auto& q:fall)q={rnd()*310,rnd()*570,rnd(),rnd()*6.28f};
 }
 float credit=0,sway=0,speed=0;
 double phase=0;
 bool particles=true,economy=false;
 Bytes defocus;
 unsigned seed=48721;
 float rnd(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;}
 struct Flake{float x,y,z,a;};
 std::vector<Flake> fall;
 Glazing(const Film& f):window(f.base),mask(GW*GH),sky(GW*GH),leafEdge(GW*GH),veil(GW*GH),dew(GW*GH){
  nativeCloth=!f.cloth.empty();
  clouds.resize(1024*368);
  for(int y=0;y<368;y++)for(int x=0;x<1024;x++){
   auto band=[&](int u){return .52f*noise(u*.01f,y*.022f)+.29f*noise(u*.016f,y*.037f)
         +.14f*noise(u*.038f,y*.055f)+.05f*noise(u*.12f,y*.122f);};
   clouds[y*1024+x]=mix(band(x),band(x-1024),sm(906,1023,x));
  }
  for(int n=0;n<2100;n++)fall.push_back({rnd()*310,rnd()*570,rnd(),rnd()*6.28f});
  // Surveyed ridge line and window coordinates on the clean plate.
  constexpr float ridge[]={354,352,347,352,358,353,352,347,352,350,344,340,346,351,344,341,345};
  for(int y=0;y<GH;y++)for(int x=0;x<GW;x++){
   int i=y*GW+x;
   auto c=read(&window[i*4]);auto a=read(&f.plate[4*(y*W+x)]);
   mask[i]=glassAt(x,y);
   reflection[i]=box(x+.38f*y,171,192,13)+.35f*box(x+.38f*y,205,210,4);
   edgeBlend[i]=sm(362,311,x)*sm(GH-1,541,y)*sm(.46f*x-38,.46f*x-8,y);
   int col=std::min(x/21,15);
   float horizon=mix(ridge[col],ridge[col+1],float(x%21)/21);
   leafEdge[i]=mask[i]&&(c.g>c.b+8||(c.g>c.r+21&&c.g>c.b-11));
   // The conservative wet mask excludes some of the sky just beside the
   // tilted casement. Relight those blue edge pixels but keep them dry.
   sky[i]=y<horizon&&!leafEdge[i]&&c.b>c.r-6&&
     (mask[i]||(x<301&&y>6+.455f*x&&c.b-c.r>72&&c.g-c.r>36));
   // Recover gauze opacity from clean and veiled radiance, limiting residuals at mullions.
   float top=20+0.25f*y+.00055f*y*y+.014f*std::max(y-380,0)*std::max(y-380,0);
   float zone=sm(top+18,top-8,x)*sm(562,549,y)*sm(342,331,x);
   float a0=(a.b-c.b)/std::max(13.f,255-c.b);
   float a1=(a.r-c.r)/std::max(16.f,255-c.r);
   float raw=sat(.76f*a1+.24f*a0);
   if(a.b<150||a.b<a.r-10)raw=0;
   veil[i]=zone*sm(.07f,.21f,raw)*std::min(.96f,raw);
  }
  // A fixed, defocused ridge and campus plate for rain. Reject taps on
  // mullions and foreground foliage so fog never smears the casement.
  defocus=window;
  for(int y=315;y<465;y++)for(int x=0;x<300;x++){
   int i=y*GW+x;
   if(!mask[i]||leafEdge[i])continue;
   C sum{};int count=0;
   for(int b=-4;b<=4;b+=2)for(int a=-4;a<=4;a+=2){
    int k=i+b*GW+a;
    if(x+a<0||!mask[k]||leafEdge[k])continue;
    sum=sum+read(&window[k*4]);count++;
   }
   write(&defocus[4*i],sum*(1.f/count));
  }
 }
 void draw(Bytes& out,const Sky&s,const meteo::Sample&m,float dt,float t,float wet,float snowDepth,float force,bool open,bool water,int bearing,JunePair& pair,float fade=1,float destinationRain=0){
  residue=water?1-fade:0;
  if(!residue){fadingDrops.clear();fadingDew.clear();}
  float cross=sinf((m.dir-bearing)*sun::rad);
  float push=force*(open?1.f:.12f)*(.16f+.102f*m.wind+.061f*std::max(0.f,m.gust-m.wind));
  breeze+=(std::min(2.f,push)-breeze)*(1-expf(-dt*2.4f));
  phase+=dt*(.83f+.18f*m.wind);
  float gust=1.26f*(noise(18+t*.74f,2.35f)-.5f)+.74f*(noise(23+t*.37f,7.5f)-.5f);
  float target=std::min(2.f,breeze)*(.7f*gust+.36f*sinf(phase)+.18f*cosf(t*3.42f)+.26f*cross);
  speed+=dt*(15*(target-sway)-6*speed);sway+=dt*speed;
  curlV+=dt*(10.f*(sway+.32f*breeze*gust-curl)-3.6f*curlV);
  curl+=dt*curlV;
  float fog=sm(12000,350,m.vis);
  float snow=sat(m.snow*.45f),storm=sat(m.rain*.18f),thick=sat(m.cloud*1.22f-.21f);
  float drizzle=sm(0,.8f,m.rain);
  float bank=sm(1750,370,m.vis)*(1-storm);
  float blur=sat(.21f*drizzle+.73f*storm+.54f*fog+.17f*snow);
  float thunder=sat(m.storm);
  float billow=sm(.16f,.57f,m.cloud);
  C mist=mix(C{31,43,71},C{192,208,219},s.light)+C{26,23,17}*snow;
  mist=mist*(1-.36f*storm-.10f*drizzle-.23f*thunder)+C{37,30,23}*bank;
  mist=mix(mist,C{36,44,55}*(1-.27f*storm)+C{25,21,15}*bank+C{12,14,16}*snow,s.deep);
  C curtain=mix(C{110,145,219},C{240,243,255},s.light)+C{49,0,-66}*(s.gold*(1-thick))+C{11,6,1}*s.lamp;
  // Gauze receives both transmitted skylight and light reflected from
  // the fittings. Keep a softer neutral fabric when the room is unoccupied.
  curtain=mix(curtain,mix(C{70,86,113},C{218,194,159},s.lamp),s.deep);
  fabric=curtain*(1-.20f*storm-.055f*thick)+C{24,16,6}*s.direct;
  const C paneTint=mix(mix(C{104,140,175},C{233,239,250},s.light),
                       mix(C{72,87,107},C{208,167,108},s.lamp),s.deep);
  float waveX[GW],waveY[GH];
  for(int x=0;x<GW;x++)waveX[x]=1.16f*sinf(.043f*x+t*.93f)+.63f*cosf(.069f*x-t*1.65f);
  float strength=std::min(3.6f,m.wind*.31f)*force;
  float drift[GH];
  for(int y=0;y<GH;y++){
   waveY[y]=sinf(t*1.13f+.029f*y)+.6f*gust*cross;
   drift[y]=6*sinf(t*.08f+y*.004f)+3*cosf(t*.11f+y*.012f);
  }
  // Fog optical depth only varies with layer distance within a frame.
  float hazeTable[257];
  float thickness=.11f*thick+.14f*drizzle+.64f*storm+.20f*snow+fog*.72f;
  for(int i=0;i<=256;i++)hazeTable[i]=1-expf(-thickness*i/256);
  // Landscape, moving high clouds and trees, all clipped at the glazing.
  float advection=fmodf(t*4.26f,1024.f);
  float high=fmodf(t*1.58f+447,1024.f);
  const C lining=mix(C{17,20,26},C{49,46,40},s.light)*(1-.62f*storm);
  const C ink=mix(C{24,29,41},C{45,62,81},s.light);
  std::array<float,33> key={s.room.r,s.room.g,s.room.b,s.hemi.r,s.hemi.g,s.hemi.b,
   s.upper.r,s.upper.g,s.upper.b,s.lower.r,s.lower.g,s.lower.b,s.light,s.lamp,s.deep,s.night,s.gold,
   mist.r,mist.g,mist.b,thick,wet,blur,bank,thickness,float(open),float(economy),paneTint.r,paneTint.g,paneTint.b};
  bool reuse=cached&&key==lastLight;
  cached=true;lastLight=key;
  pair.pass(GH,[&](int first,int end){
  for(int y=first;y<end;y++){
   const float depthMotion=sm(310,238,y)+.58f*sm(410,483,y);
   const float limb=1-sm(323,371,y)*sm(449,403,y);
   const float farDepth=.61f+.34f*sm(418,369,y);
   const float horizonFog=.93f+.07f*sm(403,364,y);
   const float grey=.48f*thick*sm(440,357,y);
   const C skyColor=mix(s.upper,s.lower,sat(y/337.f));
   for(int x=0;x<GW;x++){
   int i=y*GW+x,j=y*W+x;
   if(!mask[i]&&!sky[i]){
    if(nativeCloth||veil[i]>.01f){
     float edge=edgeBlend[i];if(edge==0)continue;
     if(reuse&&edge==1){memcpy(&out[4*j],&stationary[4*i],4);continue;}
     C clean=read(&window[4*i]);
     C original=read(&out[4*j]);
     C local=clean*mix(s.room,s.hemi,sm(338,290,x)*sm(568,534,y))+C{36,29,19}*s.lamp;
     if(s.deep>0){
      // Relight the clean mullions and sill without the baked-in blue
      // daylight. Feather into the room pass outside the reveal.
      float value=.25f*clean.r+.60f*clean.g+.15f*clean.b;
      C neutral=mix(clean,C{value,value,value},.74f);
      float rim=sm(490,540,y)*.12f+sm(170,320,x)*.09f;
      C cool=neutral*C{.19f,.226f,.303f}+C{5,7,11};
      C warm=neutral*C{.69f,.58f,.47f}*(.84f+rim)+C{16,15,12};
      C trim=mix(cool,warm,s.lamp);
      // The dry mask is wider than the actual moving sash. In the
      // overcast part of the painted sky its boundary must not widen.
      if(y>238&&y<508&&((x>=258&&x<260)||(x>271&&x<=272))){
       C outside=y<345?mix(skyColor,mist,thick):clean*s.hemi;
       trim=mix(trim,outside,x==259?.70f:1.f);
      }
      local=mix(local,trim,s.deep);
     }
     write(&out[4*j],mix(original,local,edge));
     if(edge==1)memcpy(&stationary[4*i],&out[4*j],4);
    }
    continue;
   }

   bool fixed=!sky[i]&&!leafEdge[i];
   if(reuse&&fixed){memcpy(&out[4*j],&stationary[4*i],4);continue;}
   float sample=x+(leafEdge[i]?strength*(.65f*waveY[y]+.46f*waveX[x])*depthMotion:sky[i]?drift[y]:0);
   int ix=std::clamp(int(sample),0,GW-2);
   auto tap=[&](int u){
    int k=u+GW*y;
    if((!mask[k]&&!sky[k])||sky[k]!=sky[i]||leafEdge[k]!=leafEdge[i])k=i;
    return read(&window[k*4]);
   };
   C c=sample==x?read(&window[i*4]):mix(tap(ix),tap(ix+1),sat(sample-ix));
   bool campus=x>161&&x<300&&y>396&&y<463&&c.b>c.g-10;
   // The cream roof and tan sills also satisfy the green-channel test.
   // Pull the architecture back, retaining individual leaves in front.
   float facade=box(x,166,303,8)*box(y,397,463,7)*sm(3,26,c.r-c.g);
   float nearLeaf=leafEdge[i]&&!campus?limb*(1-facade):0;
   float z=sky[i]?1.f:mix(farDepth,.13f,nearLeaf);
   if(sky[i]){
    float cloud=sm(180,244,c.r);

    c=mix(skyColor,mix(s.cloudBase,s.cloudTop,cloud),cloud)+C{12,12,9}*cloud;
    if(billow>0){
    auto column=clouds.data()+y*1024;
    int pos=x+int(advection);
    float rolling=mix(column[pos&1023],column[(pos+1)&1023],advection-int(advection));
    // Upper cirrus and lower scud travel at different speeds. Sunward
    // edges catch sky light, the denser base darkens with precipitation.
    auto cirrus=clouds.data()+1024*(55+y*2/3);
    int u=x+int(high);
    float upper=mix(cirrus[u&1023],cirrus[(u+1)&1023],high-int(high));
    float mass=.76f*rolling+.24f*upper+.69f*m.cloud;
    float cover=sm(.72f,1.01f,mass)*billow;
    float rim=sm(.58f,.80f,mass)*(1-cover)*billow;
    c=c+lining*(rim*(1-s.deep)*(.56f+.42f*upper));
    C underside=mist*(.43f+.64f*rolling+.29f*sat(y/350.f))+C{20,20,17}*(cloud*.43f*s.light);
    underside=underside+lining*((upper-.44f)*.74f+sat(y/360.f)*.12f)
       -ink*((.17f+.30f*thunder)*sm(.44f,.86f,rolling)*(1-.78f*s.deep));
    c=mix(c,underside,std::max(cover,sm(.67f,.96f,m.cloud)));

    }
   }else{
    if(!economy&&blur>0&&!leafEdge[i]&&y>=315&&y<465)
     c=mix(c,read(&defocus[i*4]),blur*box(y,329,455,10));
    if(leafEdge[i]){
     C winter=c*C{.81f,.68f,.82f}+C{46,25,17};
     C summer=c*C{.68f,.90f,.87f}+C{4,6,22};
     c=mix(winter,summer,s.season)+C{26,22,1}*(4*s.season*(1-s.season));
     float highlight=sm(137,214,c.g)*sm(40,130,c.g-c.b);
     c=c*(1-.23f*wet-.16f*thick)+C{20,32,43}*(wet*highlight);
    }
    c=c*s.hemi+C{39,13,2}*(s.gold*(1-thick));
    // Individual recessed windows in the distant building, not square
    // noise cells on the landscape. Fade at jambs and through foliage.
    if(s.night>0&&campus&&!leafEdge[i]){
     float row=y+.04f*(x-200);
     int floor=row<427?0:1;
     float u=(x-168)/18.f;
     float a=box(row,411+20*floor,419+20*floor,1.6f)*box(u-int(u),.19f,.73f,.10f);
     if(hash(int(u),floor+56)>.54f)c=mix(c,C{224,166,98},a*s.night*.67f);
    }
    if(snowDepth>0&&leafEdge[i]&&y>2&&!leafEdge[i-2*GW])c=mix(c,mist,snowDepth);
   }
   // Beer-Lambert approximation with a longer path to distant buildings.
   float haze=hazeTable[int(256*sat(z))];
   if(sky[i])haze*=.35f;
   haze=mix(haze,mix(horizonFog,.22f,nearLeaf),bank);
   c=mix(c,mist,haze);
   if(y>380&&wet>0)c=c+C{9,16,20}*(wet*hash(x/7,y/2));
   if(!sky[i]&&!nearLeaf&&y>320)c=mix(c,mist,grey);
   if(bank>0)c=mix(c,mist,bank*(1-nearLeaf)*.84f*box(y,318,461,14));
   // Shallow Fresnel wash and a slanting reflection of the upper reveal.
   if(!open||x<273||y<237){
    float glint=reflection[i];
    if(s.deep>0){
     float edge=sm(253,299,x)+sm(489,538,y);
     float lightbar=box(x,31,221,14)*box(y-.29f*x,150,155,6)
                  +.45f*box(x,146,282,12)*box(y-.29f*x,185,189,5);
     c=c+C{15,10,5}*((.29f+edge*.58f)*s.deep*s.lamp)
        +C{39,26,12}*(lightbar*s.deep*s.lamp);
    }
    c=mix(c,paneTint,.018f+.024f*wet+glint*(.035f+.055f*s.lamp));
   }
   if(s.stars>.01f&&sky[i]&&hash(x,y)>.9991f)c=c+C{122,128,135}*(s.stars*(1-m.cloud));
   write(&out[4*j],c);
   if(fixed)memcpy(&stationary[4*i],&out[4*j],4);
  }
  }
  });
  auto put=[&](int x,int y,C color,float a){
   if(x>=0&&x<GW&&y>=0&&y<GH&&mask[y*GW+x]){
    auto p=&out[4*(y*W+x)];write(p,mix(read(p),color,sat(a)));
   }
  };
  float lean=cross*std::min(.95f,m.wind*.078f),density=sat(sqrtf(m.rain/20.f));
  for(size_t i=0;particles&&i<fall.size();i+=economy?2:1){
   auto &q=fall[i];bool ice=i>=1500;
   float f=ice?snow*600-(i-1500):density*1500-i;
   if(f<=0)continue;
   float vy=(ice?29:355)*(1+1.75f*q.z);
   q.y=fmodf(q.y+dt*vy,570.f);q.x=fmodf(310+q.x+dt*(lean*vy+(ice?18*sinf(t*1.7f+q.a):0)),310.f);
   float opacity=sat(f)*(.15f+.49f*q.z+.13f*storm)*(.48f+.52f*s.light);
   if(ice){
    float radius=.55f+2.52f*q.z*q.z;
    int r=int(radius+.5f);
    for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++){
     float edge=sat(radius+.5f-sqrtf(a*a+b*b));
     if(edge>0)put(q.x+a,q.y+b,{245,251,255},opacity*edge);
    }
   }else{
    int len=2+int(10*q.z+5*storm);
    for(int d=0;d<len;d++){
     float px=q.x-d*lean;
     if(px<0)continue;
     int x=int(px);float k=opacity*(1-d/float(len)),a=px-x;
     if(economy)put(x,q.y-d,{207,233,255},k);
     else{
      put(x,q.y-d,{207,233,255},k*(1-a));
      put(x+1,q.y-d,{207,233,255},k*a);
     }
    }
   }
  }
  if(!water){drops.clear();credit=0;}
  if(open)for(int y=237;y<GH;y++)for(int x=273;x<300;x++)dew[y*GW+x]=0;
  // A retiring storm may still be visible, but it cannot deposit water
  // into the new channel. The old film is sampled read-only until fade=1.
  if(water&&(fade==1||destinationRain>0))credit+=dt*fade*(economy?.64f:1.f)*(16*density+61*std::min(1.f,m.rain/13));
  while(credit>=1){
   credit--;int x=22+int(273*rnd()),y=36+int(491*rnd());
   if(drops.size()<300&&paneWet(x,y,open))drops.push_back({float(x),float(y),.74f+(1.48f+1.11f*storm)*rnd()});
  }
  for(size_t i=0;i<drops.size();++i){
   auto& a=drops[i];
   for(size_t j=i+1;j<drops.size();++j){
    auto& b=drops[j];float dx=b.x-a.x,dy=b.y-a.y;
    if(b.r>0&&a.r>0&&dx*dx+dy*dy<(a.r+b.r)*(a.r+b.r)){
     ++merges;
     float portion=b.r*b.r/(a.r*a.r+b.r*b.r);
     a.x+=dx*portion;a.y+=dy*portion;
     a.r=std::min(6.f,sqrtf(a.r*a.r+b.r*b.r));b.r=0;
    }
   }
   if(a.r<=0)continue;
   a.v+=dt*(std::max(0.f,a.r-2.7f)*145-a.v*3.5f);
   a.r+=dt*(.18f*storm+.044f*drizzle-.079f-.002f*a.v-.085f*(1-wet));
   a.x+=lean*a.v*dt*(.042f+.018f*sinf(.17f*a.y));
   a.y+=a.v*dt;
   if(!paneWet(int(a.x),int(a.y),open)){a.r=0;continue;}
   if(a.v>2)for(int y=int(a.y);y>=int(a.y-a.v*dt)&&y>=0;--y)
    if(paneWet(int(a.x),y,open)){dew[y*GW+int(a.x)]=1;trails=true;}
  }
  drops.erase(std::remove_if(drops.begin(),drops.end(),[](Drop d){return d.r<.45f;}),drops.end());
  bool check=!nativeCloth||trails||!fadingDew.empty();
  trails=false;
  for(int y=0;y<GH;y++){
   float depth=y/555.f;
   float wave=depth*(mix(sway,curl,depth*depth)+.23f*breeze*sinf(phase-y*.011f));
   float dx=std::clamp(wave*28.f,-29.f,30.f);
   float dy=std::clamp(wave*15.f+depth*4*curlV,-13.f,21.f);
   offsetX[y]=dx;offsetY[y]=dy;
   twist[y]=depth*(curl-sway+.23f*breeze*sinf(phase*.71f-y*.017f));
   if(!check)continue;
   for(int x=0;x<GW;x++){
    int i=y*GW+x;
    if(!fadingDew.empty()&&fadingDew[i]>0&&paneWet(x,y,open))put(x,y,paneTint,.26f*residue*fadingDew[i]);
    if(dew[i]>0){if(water&&paneWet(x,y,open))put(x,y,paneTint,.26f*dew[i]);
     dew[i]=water?std::max(0.f,dew[i]-dt*(.10f+.09f*(1-wet))):0;trails|=dew[i]>0;}
    if(nativeCloth)continue;
    float px=x-dx*std::min(1.f,x*.014f),py=y+dy*(.34f+.0023f*x);
    if(px<0||px>=GW-1||py<0||py>=GH-1)continue;
    int k=int(py)*GW+int(px);float fx=px-int(px),fy=py-int(py);
    float a=mix(mix(veil[k],veil[k+1],fx),mix(veil[k+GW],veil[k+GW+1],fx),fy);
    if(a>.008f){
     auto p=&out[4*(y*W+x)];
     write(p,mix(read(p),curtain*(.97f+.035f*wave),a));
    }
   }
  }
 }
};
}
