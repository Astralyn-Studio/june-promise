#pragma once
#include "weather.hpp"
namespace june::light {
constexpr int GW=384,GH=576;
inline bool glassAt(int x,int y){
 if(x<0||x>298||y<13+.465f*x||y>541-.107f*x)return false;
 return !(x>=3&&x<=21)&&!(x>=117&&x<=134)&&!(x>=258&&x<=272&&y>229)
  &&fabsf(y-122-.375f*x)>12;
}
// Water is stored in coordinates of the pane, never in room coordinates.
struct Drop{float x,y,r,v=0;};
struct Glazing{
 const Bytes& window;
 Bytes mask,sky,leafEdge;
 std::vector<float> veil,dew;
 std::vector<Drop> drops;
 float credit=0,sway=0,speed=0,phase=0;
 bool particles=true;
 unsigned seed=48721;
 float rnd(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;}
 struct Flake{float x,y,z,a;};
 std::vector<Flake> fall;
 Glazing(const Film& f):window(f.base),mask(GW*GH),sky(GW*GH),leafEdge(GW*GH),veil(GW*GH),dew(GW*GH){
  for(int n=0;n<2100;n++)fall.push_back({rnd()*310,rnd()*570,rnd(),rnd()*6.28f});
  for(int y=0;y<GH;y++)for(int x=0;x<GW;x++){
   int i=y*GW+x;
   auto c=read(&window[i*4]);auto a=read(&f.plate[4*(y*W+x)]);
   mask[i]=glassAt(x,y);
   sky[i]=mask[i]&&y<345&&c.b>c.r+7&&c.b>c.g;
   leafEdge[i]=mask[i]&&(c.g>c.b+10||c.g>c.r+24);
   // Recover gauze opacity from clean and veiled radiance, limiting residuals at mullions.
   float top=20+0.25f*y+.00055f*y*y+.014f*std::max(y-380,0)*std::max(y-380,0);
   float zone=sm(top+18,top-8,x)*sm(562,549,y)*sm(342,331,x);
   float a0=(a.b-c.b)/std::max(13.f,255-c.b);
   float a1=(a.r-c.r)/std::max(16.f,255-c.r);
   float raw=sat(.76f*a1+.24f*a0);
   if(a.b<150||a.b<a.r-10)raw=0;
   veil[i]=zone*sm(.07f,.21f,raw)*std::min(.96f,raw);
  }
 }
 void draw(Bytes& out,const Sky&s,const meteo::Sample&m,float dt,float t,float wet,float snowDepth,float force,bool open,bool water,int bearing){
  float cross=sinf((m.dir-bearing)*sun::rad);
  float breeze=force*(open?1.f:.15f)*(.16f+.095f*m.wind+.056f*std::max(0.f,m.gust-m.wind));
  phase+=dt*(.83f+.18f*m.wind);
  float gust=noise(18+t*.74f,2.35f)*2-1;
  float target=std::min(2.f,breeze)*(.7f*gust+.36f*sinf(phase)+.18f*cosf(t*3.42f)+.26f*cross);
  speed+=dt*(15*(target-sway)-6*speed);sway+=dt*speed;
  float fog=std::clamp(2000.f/std::max(200.f,m.vis),.03f,1.f);
  float snow=sat(m.snow*.45f),storm=sat(m.rain*.18f),thick=sat(m.cloud*1.22f-.21f);
  C mist=mix(C{53,73,116},C{160,189,213},s.light)+C{28,16,8}*snow;
  C curtain=mix(C{110,145,219},C{240,243,255},s.light)+C{49,0,-66}*(s.gold*(1-thick))+C{11,6,1}*s.lamp;
  int wiggle[GH],drift[GH];
  for(int y=0;y<GH;y++){
   wiggle[y]=int(roundf(std::min(3.8f,m.wind*.34f)*force*(sinf(t*1.68f+.036f*y)+gust*cross)));
   drift[y]=int(6*sinf(t*.08f+y*.004f)+3*cosf(t*.11f+y*.012f));
  }
  // Landscape, moving high clouds and trees, all clipped at the glazing.
  for(int y=0;y<GH;y++)for(int x=0;x<GW;x++){
   int i=y*GW+x,j=y*W+x;
   if(!mask[i]){
    if(veil[i]>.01f)write(&out[4*j],read(&window[4*i])*s.hemi+C{65,51,32}*s.lamp);
    continue;
   }
   int k=std::clamp(x+(leafEdge[i]?wiggle[y]:sky[i]?drift[y]:0),0,GW-1)+GW*y;
   if(!mask[k]||sky[k]!=sky[i])k=i;
   C c=read(&window[k*4]);
   float z=sky[i]?1.f:leafEdge[i]?.21f:.68f;
   if(sky[i]){
    float cloud=sm(180,244,c.r);
    C skyColor=mix(s.upper,s.lower,sat(y/337.f));
    c=mix(skyColor,mix(s.cloudBase,s.cloudTop,cloud),cloud)+C{12,12,9}*cloud;
    float shade=.47f*noise(x*.016f+t*.073f,y*.037f)+.53f*noise(x*.038f+t*.11f,y*.055f);
    c=mix(c,mist*(.68f+.42f*shade),sat((thick+shade-.41f)*1.12f)*m.cloud);
    if(s.stars>.2f&&hash(x,y)>.9991f)c=c+C{161,155,140}*(s.stars*(1-m.cloud));
   }else{
    if(leafEdge[i])c=mix(c,C{171,145,94},.34f*(1-s.season));
    c=c*s.hemi+C{39,13,2}*(s.gold*(1-thick));
    if(y>401&&y<466&&x>=170&&c.b>c.r&&c.b<110&&hash(x/11,y/13)>.72f)
     c=mix(c,C{255,187,87},s.night*.87f);
    if(snowDepth>0&&leafEdge[i]&&y>2&&!leafEdge[i-2*GW])c=mix(c,mist,snowDepth);
   }
   float haze=sat((fog-.07f)*z*(1-.68f*storm)+.10f*storm+.002f*std::max(0.f,m.rh-75)+.16f*snow);
   c=mix(c,mist,haze);
   if(y>380)c=c+C{9,16,20}*(wet*hash(x/7,y/2));
   write(&out[4*j],c);
  }
  auto put=[&](int x,int y,C color,float a){
   if(x>=0&&x<GW&&y>=0&&y<GH&&mask[y*GW+x]){
    auto p=&out[4*(y*W+x)];write(p,mix(read(p),color,sat(a)));
   }
  };
  float lean=cross*std::min(.95f,m.wind*.078f),density=sat(sqrtf(m.rain/20.f));
  for(size_t i=0;particles&&i<fall.size();++i){
   auto &q=fall[i];bool ice=i>=1500;
   float f=ice?snow*600-(i-1500):density*1500-i;
   if(f<=0)continue;
   float vy=(ice?29:355)*(1+1.75f*q.z);
   q.y=fmodf(q.y+dt*vy,570.f);q.x=fmodf(310+q.x+dt*(lean*vy+(ice?18*sinf(t*1.7f+q.a):0)),310.f);
   float opacity=sat(f)*(.22f+.52f*q.z)*(.48f+.52f*s.light);
   if(ice){
    int r=int(2.5f*q.z);
    for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++)if(a*a+b*b<=r*r+1)put(q.x+a,q.y+b,{245,251,255},opacity);
   }else{
    int len=3+int(13*q.z);
    for(int d=0;d<len;d++)put(q.x-d*lean,q.y-d,{207,233,255},opacity*(1-d/float(len)));
   }
  }
  if(!water){drops.clear();credit=0;}
  if(water)credit+=dt*(8*density+38*std::min(1.f,m.rain/10));
  while(credit>=1){
   credit--;int x=22+int(273*rnd()),y=36+int(491*rnd());
   if(drops.size()<225&&glassAt(x,y))drops.push_back({float(x),float(y),.8f+2.45f*rnd()});
  }
  for(size_t i=0;i<drops.size();++i){
   auto& a=drops[i];
   for(size_t j=i+1;j<drops.size();++j){
    auto& b=drops[j];float dx=b.x-a.x,dy=b.y-a.y;
    if(b.r>0&&a.r>0&&dx*dx+dy*dy<(a.r+b.r)*(a.r+b.r)){
     a.r=std::min(6.f,sqrtf(a.r*a.r+b.r*b.r));b.r=0;
    }
   }
   if(a.r<=0)continue;
   a.v+=dt*(std::max(0.f,a.r-2.7f)*145-a.v*3.5f);
   a.r-=dt*(.09f+.002f*a.v);
   a.y+=a.v*dt;
   if(!glassAt(int(a.x),int(a.y))){a.r=0;continue;}
   if(a.v>2)for(int y=int(a.y);y>=int(a.y-a.v*dt)&&y>=0;--y)
    if(glassAt(int(a.x),y))dew[y*GW+int(a.x)]=1;
   int r=int(a.r+1);
   for(int u=-r;u<=r;u++)for(int v=-r;v<=r;v++){
    float rr=(u*u+v*v)/(a.r*a.r+.02f);if(rr>1)continue;
    int x=a.x+u,y=a.y+v;
    if(!glassAt(x-u*2,y-v*2))continue;
    C c=read(&out[4*((y-v*2)*W+x-u*2)]);
    put(x,y,c*(.84f+.17f*rr)+C{99,112,128}*(u<=0&&v<0&&rr>.24f?.94f:.08f),.79f);
   }
  }
  drops.erase(std::remove_if(drops.begin(),drops.end(),[](Drop d){return d.r<.45f;}),drops.end());
  for(int y=0;y<GH;y++){
   float depth=y/555.f;
   float wave=depth*(sway+.21f*std::min(2.f,breeze)*sinf(phase-y*.011f));
   float dx=wave*24.f,dy=wave*18.f;
   for(int x=0;x<GW;x++){
    int i=y*GW+x;
    if(dew[i]>0){if(water)put(x,y,mist,.42f*dew[i]);dew[i]=std::max(0.f,dew[i]-dt*.16f);}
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
