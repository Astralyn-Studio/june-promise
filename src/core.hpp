#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <emmintrin.h>
extern "C" size_t ZSTD_decompress(void*,size_t,const void*,size_t);
namespace june {
using Bytes=std::vector<uint8_t>;
struct Block { const uint8_t* data; size_t count; };
struct Film {
 int width,height,frames,hz,stride,tile,index=-1;
 std::vector<Block> chunks;
 Bytes cloth;
 Block details[3]{};
 Bytes atlas,base,pixels,plate,nightKey,goldKey;
 static void unpack(Block b,Bytes& out){
  if(ZSTD_decompress(out.data(),out.size(),b.data,b.count)!=out.size())throw std::runtime_error("Frame checksum or size");
 }
 Film(const uint8_t* data,size_t size){
  auto next=[&](){if(size<4)throw std::runtime_error("Short header");
   uint32_t n;memcpy(&n,data,4);data+=4;size-=4;return n;};
  auto block=[&](){uint32_t n=next();if(!n||n>size)throw std::runtime_error("Short block");
   Block b{data,n};size-=n;data+=n;return b;};
  auto version=next();
  if(version==0x3534504a||version==0x3035504a){
   width=1672;height=941;tile=1536;hz=30;frames=1;index=0;stride=1;
   for(auto q:{&atlas,&plate,&base,&nightKey,&goldKey}){
    q->resize(4*(q==&atlas?tile*tile:q==&base?384*576:width*height));unpack(block(),*q);
   }
   if(version==0x3035504a){
    cloth.resize(882*1322);
    unpack(block(),cloth);
    for(auto& detail:details)detail=block();
   }
   if(size)throw std::runtime_error("Trailing asset data");
   return;
  }
  if(version!=0x32504a)throw std::runtime_error("Format");
  width=next();height=next();frames=next();hz=next();stride=next();tile=next();
  if(width<1||width>7680||height<1||height>4320||frames<1||frames>36000||hz<1||hz>120||stride<1||tile!=1536)
   throw std::runtime_error("Geometry");
  atlas.resize(tile*tile*4);unpack(block(),atlas);
  if(width!=424||height!=600)throw std::runtime_error("Crop");
  plate.resize(1672*941*4);unpack(block(),plate);
  for(int i=0;i<frames;++i)chunks.push_back(block());
  if(size)throw std::runtime_error("Unexpected data");
  base.resize(width*height*4);unpack(chunks[0],base);pixels=base;width=1672;height=941;index=0;delta.resize(base.size());
 }
 void seek(int n){
  if(index==n)return;
  if(n<0||n>=frames)throw std::runtime_error("Frame number");
  if(n==0){pixels=base;index=0;return;}
  int key=n/stride*stride;
  if(index>n||index<key) {pixels=base;index=key?key-1:0;}
  while(index<n){
   int j=index+1;unpack(chunks[j],delta);
   const auto& ref=j%stride?pixels:base;
   size_t k=0;
   for(;k+16<=pixels.size();k+=16){
    auto a=_mm_loadu_si128((const __m128i*)(ref.data()+k));
    auto b=_mm_loadu_si128((const __m128i*)(delta.data()+k));
    _mm_storeu_si128((__m128i*)(pixels.data()+k),_mm_add_epi8(a,b));
   }
   for(;k<pixels.size();++k)pixels[k]=ref[k]+delta[k];
   index=j;
  }
 }
 private: Bytes delta;
};
struct View {int x,y,w,h;};
inline View fit(int w,int h){
 int a=w,b=h;
 if(int64_t(w)*9>int64_t(h)*16)a=(h*16+4)/9;
 else b=(w*9+8)/16;
 return {(w-a)/2,(h-b)/2,a,b};
}
// Day serial relative to 1970-01-01. Exam setting is a Shanghai civil date.
inline int serial(int y,int m,int d){
 constexpr int month[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
 bool leap=y%4==0&&(y%100!=0||y%400==0);
 if(y<1970||y>9999||m<1||m>12||d<1||d>month[m]+(leap&&m==2))return -1;
 int k=y-1,s=365*k+k/4-k/100+k/400+d-719163;
 for(int i=1;i<m;i++)s+=month[i]+(leap&&i==2);
 return s;
}
inline int dateSerial(int date){return serial(date/10000,date/100%100,date%100);}
inline int days(int target,int64_t unixTime){
 int day=dateSerial(target);
 if(day<0)return -1;
 return std::max(0,day-int((unixTime+8*3600)/86400));
}
struct Options {int target=0,scale=100,dx=0,dy=0,visible=1;};
struct Glyph {int k;double x,y,w;};
inline std::vector<Glyph> layout(int n,const Options& o){
 std::string digits=std::to_string(n);
 double scale=.01*o.scale;
 std::vector<Glyph> g;
 auto put=[&](int i,double x,double y,double w,double s){
  double q=w*384/360*s;
  g.push_back({i,878+o.dx+(x-878)*s-q/32,354+o.dy+(y-354)*s-q/32,q});
 };
 int line[]={1,0,-1,1,-1};
 for(int i=0;i<5;i++)put(i,878-2*102-34+i*102,250+line[i],68,scale);
 int width=73;
 for(char d:digits)width+=d=='1'?71:96;
 double x=890-width/2.;
 double s=scale*std::min(1.,480./width);
 int shift[]={1,-1,0,1,0,1};
 int i=0;
 for(char d:digits){put(d-'0'+6,x,324+shift[i++%6],135,s);x+=d=='1'?71:96;}
 put(5,x+5,387,70,s);
 return g;
}
struct Chalk {
 struct Dot {int p;float a;};
 std::vector<Dot> ink;
 void build(const Film& film,int n,const Options& o,int width=1672,int height=941){
  ink.clear();if(!o.visible)return;
  double sx=width/1672.,sy=height/941.;
  for(auto g:layout(n,o)){
   double left=g.x*sx,top=g.y*sy,w=g.w*sx,h=g.w*sy;
   for(int y=int(top);y<=top+h;y++)for(int x=int(left);x<=left+w;x++){
    int sum=0;
    for(int j=0;j<5;j++)for(int i=0;i<5;i++){
     int xx=int((x-left+(i+.5)/5)*384/w),yy=int((y-top+(j+.5)/5)*384/h);
     if(xx>=0&&xx<384&&yy>=0&&yy<384)sum+=film.atlas[((xx+384*(g.k%4))+film.tile*(yy+384*(g.k/4)))*4+3];
    }
    if(sum&&x>=0&&y>=0&&x<width&&y<height)ink.push_back({(y*width+x)*4,sum/(25.f*255)});
   }
  }
 }
 void draw(Bytes& image,float opacity) const{
  for(auto dot:ink){
   auto p=&image[dot.p];float a=dot.a*opacity;
   float sun=std::clamp((p[2]-28.f)/150.f,0.f,1.f)*std::clamp((p[1]-p[0]+10.f)/20.f,0.f,1.f);
   float color[]={239-29*sun,240+7*sun,245+10*sun};
   for(int i=0;i<3;i++)p[i]=uint8_t(p[i]+(color[i]-p[i])*a+.5f);
  }
 }
};
}
