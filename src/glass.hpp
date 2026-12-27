#pragma once
#include <array>
#include <map>
#include <cwchar>
#include <windowsx.h>
extern "C" const uint8_t ui_pack[],ui_end[];
extern "C" unsigned long long ZSTD_getFrameContentSize(const void*,size_t);
namespace bell {
#include "icons.inc"
using U=uint32_t;
using std::clamp;
using std::min;
using std::max;
using std::to_wstring;
inline float sat(float v){return clamp(v,0.f,1.f);}
inline float ease(float v){v=sat(v);return v*v*(3-2*v);}
inline U blend(U x,U y,float a){return Scaler::lerp(x,y,U(sat(a)*256+.5f));}
inline float sq(float a){return a*a;}
inline wstring format(const wchar_t*f,...){
 wchar_t buf[256]={};va_list args;va_start(args,f);vswprintf(buf,256,f,args);va_end(args);return buf;
}
struct Sheet{
 int w=0,h=0;const unsigned char *addr=nullptr;
 struct Letter{int index=0;float step=0;};
 std::map<int,Letter> letters;
 Letter get(int c)const{
  auto i=letters.find(c);if(i!=letters.end())return i->second;
  auto fallback=letters.find('?');return fallback==letters.end()?Letter{0,32}:fallback->second;
 }
 U rgb(float x,float y)const{
  x=clamp(x,0.f,w-1.001f);y=clamp(y,0.f,h-1.001f);
  int l=int(x),t=int(y),u=int((x-l)*256),v=int((y-t)*256);
  auto p=(const U*)addr+t*w+l;
  return Scaler::lerp(Scaler::lerp(p[0],p[1],u),Scaler::lerp(p[w],p[w+1],u),v);
 }
};
struct Canvas{
 Bytes data;Sheet art[9];
 std::vector<U> background,pixels;
 Scaler resize;
 std::vector<View> dirtyTiles;
 float z=1,delta=0,alpha=1;
 int W=0,H=0;
 const U* room=nullptr;
 void load(){
  if(!data.empty())return;
  auto n=ui_end-ui_pack;
  auto size=ZSTD_getFrameContentSize(ui_pack,n);
  if(size>64000000)throw std::runtime_error("atlas");
  data.resize(size);
  Film::unpack({ui_pack,size_t(n)},data);
  size_t p=0;
  auto word=[&](){if(p+4>size)throw std::runtime_error("sheet");U t;memcpy(&t,&data[p],4);p+=4;return int(t);};
  for(auto& a:art){
    a.w=word();a.h=word();int c=word();a.addr=data.data()+p;p+=a.w*a.h*c;
    int count=word();
    for(int i=0;i<count;i++){int code=word();a.letters[code]={i,word()/100.f};}
  }
 }
 void release(){std::vector<U>().swap(background);std::vector<U>().swap(pixels);resize=Scaler{};W=H=0;room=nullptr;}
 void start(const Bytes& picture,int width,int height,bool lite){
  load();room=(const U*)picture.data();
  int w=min(width,lite?1600:3840),h=max(1,int(w*height/double(max(width,1))+.5));
  bool first=W!=w||H!=h;
  W=w;H=h;z=W/1440.f;
  background.resize(W*H);dirtyTiles.clear();
  resize.sample(picture,1672,941,W,H,first,[&](int x,int y,int a,int b,const void* src){
   dirtyTiles.push_back({x,y,a,b});
   for(int j=0;j<b;j++)memcpy(background.data()+(y+j)*W+x,(const U*)src+j*a,a*4);
  });
  pixels.resize(background.size());delta=0;alpha=1;
 }
 template<class F> void area(float x,float y,float w,float h,F f){
  int l=max(0,int(x*z)),r=min(W,int(ceilf((x+w)*z)));
  int t=max(0,int((y+delta)*z)),b=min(H,int(ceilf((y+h+delta)*z)));
  float inv=1/z;
  for(int j=t;j<b;j++){
   U* row=pixels.data()+j*W;
   for(int i=l;i<r;i++)f(row[i],(i+.5f)*inv-x,(j+.5f)*inv-y-delta);
  }
 }
 static float sdf(float u,float v,float w,float h,float r){
  float a=r-min(u,w-u),b=r-min(v,h-v);
  return (min(a,b)<0?max(a,b):sqrtf(a*a+b*b))-r;
 }
 void box(float x,float y,float w,float h,float r,U color,float a=1,float stroke=0){
  area(x,y,w,h,[&](U&p,float u,float v){
   float d=sdf(u,v,w,h,r);
   if(stroke>0)d=max(d,-stroke-d);
   p=blend(p,color,a*(.5f-clamp(d*z,-.5f,.5f)));
  });
 }
 void dot(float x,float y,float r,U c,float a=1,float stroke=0){box(x-r,y-r,2*r,2*r,r,c,a,stroke);}
 void line(float x,float y,float X,float Y,U c,float a=1,float width=1){
  float dx=X-x,dy=Y-y,inv=1/max(.001f,dx*dx+dy*dy);
  float l=min(x,X)-width,t=min(y,Y)-width;
  area(l,t,fabsf(dx)+2*width,fabsf(dy)+2*width,[&](U&p,float u,float v){
   u+=l-x;v+=t-y;float h=sat((u*dx+v*dy)*inv);
   float d=sqrtf(sq(u-dx*h)+sq(v-dy*h));
   p=blend(p,c,a*sat(.5f+z*(.5f*width-d)));
  });
 }
 void mask(const Sheet&s,int sx,int sy,int d,float x,float y,float size,U c,float opacity){
  float k=d/size;
  area(x,y,size,size,[&](U&p,float u,float v){
   auto sample=[&](float a,float b){
    a=clamp(a,0.f,d-1.001f);b=clamp(b,0.f,d-1.001f);
    int i=int(a),j=int(b);
    auto q=s.addr+(sy+j)*s.w+sx+i;
    a-=i;b-=j;
    float t=(1-a)*q[0]+a*q[1],m=(1-a)*q[s.w]+a*q[s.w+1];
    return t+(m-t)*b;
   };
   const float a=u*k-.5f,b=v*k-.5f,h=k*.234f/z;
   float strength=h<.375f?sample(a,b):
    .25f*(sample(a-h,b-h)+sample(a+h,b-h)+sample(a-h,b+h)+sample(a+h,b+h));
   if(strength>0)p=blend(p,c,strength*(opacity/255));
  });
 }
 void icon(int n,float x,float y,float s,U c,float a=1){mask(art[3],n%8*80,n/8*80,80,x-s/2,y-s/2,s,c,a);}
 void text(float x,float y,const wstring&s,float em,U c,float align=0,int font=0,float spacing=0,float opacity=1){
  auto &f=art[font];int size=font==1?176:64,d=size+16;float scale=em/size;
  if(align!=0)for(auto k:s)x-=align*(f.get(k).step*scale+spacing);
  for(auto k:s){
   auto g=f.get(k);float step=g.step*scale;
   if(k!=32)mask(f,g.index%16*d,g.index/16*d,d,x+step/2-d*scale/2,y-d*scale/2,d*scale,c,opacity);
   x+=step+spacing;
  }
 }
 void sprite(int n,float x,float y,float w,float h,float tilt=0){
  auto&s=art[n];float ca=cosf(tilt),sa=sinf(tilt),pad=tilt?22:0;
  area(x-pad,y,w+pad*2,h+3,[&](U&p,float u,float v){
   u-=pad+w*.5625f;
   int i=int((ca*u+sa*v+w*.5625f)*s.w/w),j=int((ca*v-sa*u)*s.h/h);
   if(i>=0&&i<s.w&&j>=0&&j<s.h){
    auto q=s.addr+4*(j*s.w+i);p=blend(p,*(const U*)q,q[3]/255.f);
   }
  });
 }
 void photo(float x,float y,float w,float h,float zoom=1,float fx=.5f,float fy=.5f){
  float s=min(1672/w,941/h)/zoom;
  Sheet src;src.w=1672;src.h=941;src.addr=(const uint8_t*)room;
  area(x,y,w,h,[&](U&p,float u,float v){
   float a=sat(.5f-sdf(u,v,w,h,15)*z);
   p=blend(p,src.rgb((1672-w*s)*fx+u*s,(941-h*s)*fy+v*s),a);
  });
  box(x,y,w,h,15,0xffffff,.38,1);
 }
 // A 72 by 41 area-sampled image is blurred before interpolation into the panel.
 U tiny[41*72],tmp[41*72];
 void blur(){
  for(int j=0;j<41;j++)for(int i=0;i<72;i++){
   int r=0,g=0,b=0;
   for(int v=0;v<4;v++)for(int u=0;u<4;u++){
    U q=room[int((j+(v+.5f)/4)*941/41)*1672+int((i+(u+.5f)/4)*1672/72)];
    r+=(q>>16)&255;g+=(q>>8)&255;b+=q&255;
   }
   tiny[j*72+i]=((r/16)<<16)|((g/16)<<8)|(b/16);
  }
  for(int k=0;k<3;k++)for(int step:{1,72}){
   for(int i=0;i<72*41;i++){
    int x=step==1?i%72:i/72;
    U lo=tiny[i-(x>0?step:0)],hi=tiny[i+(x<(step==1?71:40)?step:0)];
    tmp[i]=Scaler::lerp(tiny[i],Scaler::lerp(lo,hi,128),128);
   }memcpy(tiny,tmp,sizeof(tmp));
  }
 }
 void glass(float x,float y,float w,float h,float r,U tint,U shine,float frost,bool shadow=true){
  Sheet s;s.w=72;s.h=41;s.addr=(const unsigned char*)tiny;
  float b=shadow?48:0;
  area(x-b,y-b,w+2*b,h+2*b,[&](U&p,float u,float v){
   u-=b;v-=b;float d=sdf(u,v,w,h,r);
   if(d>1){
    if(shadow)p=blend(p,0x0e203f,.32f*sq(sat(1-d/47))*(v<0?.45f:1));
    return;
   }
   U base=s.rgb((u+x)/20-.5f,(v+y)*41/810-.5f);
   U f=blend(base,tint,frost);
   float spot=sat(1-u/w*1.33f-v/h*1.22f);
   f=blend(f,shine,spot*spot*.68f);
   f=blend(f,0xffffff,sat((d+1.15f)*z+.5f)*(.31f+.36f*(1-v/h)));
   p=blend(p,f,sat(.5f-d*z));
  });
 }
};
} // namespace bell
