#pragma once
#include "parallel.hpp"
// Pixel-centered bilinear sampling, two 8-bit channels per multiply.
// Avoid relying on driver-specific HALFTONE quality and high per-pixel cost.
struct Scaler {
 struct Coord {int lo,hi;uint32_t weight;};
 std::vector<Coord> horizontal,vertical;
 struct Scratch {std::vector<uint32_t> output,rowA,rowB;};
 Scratch lanes[2];
 static void map(std::vector<Coord>& a,int source,int target){
  a.resize(target);
  for(int i=0;i<target;i++){
   double t=std::max(0.,(i+.5)*source/target-.5);
   int l=(int)t;
   a[i]={l,std::min(l+1,source-1),uint32_t((t-l)*256+.5)};
  }
 }
 static uint32_t lerp(uint32_t a,uint32_t b,uint32_t f){
  constexpr uint32_t mask=0x00ff00ff;
  return ((((a&mask)*(256-f)+(b&mask)*f+0x800080)>>8)&mask)|
         ((((a>>8)&255)*(256-f)+((b>>8)&255)*f+128)&0xff00);
 }

 june::Bytes previous;
 template<class Blit> void sample(const june::Bytes& src,int sw,int sh,int w,int h,bool force,Blit blit,JunePair* pair=nullptr,bool retained=false,bool windowOnly=false){
  if((int)horizontal.size()!=w||(int)vertical.size()!=h){
   map(horizontal,sw,w);map(vertical,sh,h);force=true;
  }
  if(previous.size()!=src.size())force=true;
  // Each tile compares its exact bilinear sampling footprint, including edge taps.
  auto changed=[&](int x,int y,int end,int bot){
   // Include bilinear edge taps in both the change test and the retained copy.
   if(windowOnly&&(x>=384*w/sw||y>=576*h/sh))return false;
   if(force)return true;
   if(retained&&(horizontal[x].lo>=384||vertical[y].lo>=576)&&
      (horizontal[end-1].hi<1050||horizontal[x].lo>=1117||vertical[bot-1].hi<146||vertical[y].lo>=213))return false;
   int lo=horizontal[x].lo,hi=horizontal[end-1].hi;
   for(int k=vertical[y].lo;k<=vertical[bot-1].hi;k++){
    size_t offset=4ull*(sw*k+lo);
    if(memcmp(src.data()+offset,previous.data()+offset,4*(hi-lo+1)))return true;
   }
   return false;
  };
  // Independent horizontal bands reuse the scene's persistent partner.
  // Only the memory compositor opts in. Win32 and GL calls stay on the UI thread.
  constexpr int tw=112,th=80;
  auto bands=[&](int first,int endRow){
  auto& scratch=lanes[first/th];
  auto& rowA=scratch.rowA;auto& rowB=scratch.rowB;auto& output=scratch.output;
  rowA.resize(w);rowB.resize(w);
  auto patch=[&](int x,int y,int end,int bot){
   int width=end-x;
   if(output.size()<size_t(width)*(bot-y))output.resize(size_t(width)*(bot-y));
   auto scan=[&](int j,std::vector<uint32_t>& dst){
    auto p=src.data()+size_t(j)*sw*4;
    for(int i=0;i<width;i++){auto q=horizontal[i+x];
     uint32_t a,b;memcpy(&a,p+4*q.lo,4);memcpy(&b,p+4*q.hi,4);
     dst[i]=lerp(a,b,q.weight);
    }
   };
   int last=-1;
   for(int k=y;k<bot;k++){
    auto v=vertical[k];
    if(v.lo!=last){
     if(last>=0&&v.lo==last+1)rowA.swap(rowB);else scan(v.lo,rowA);
     scan(v.hi,rowB);last=v.lo;
    }
    auto line=output.data()+size_t(k-y)*width;
    auto mix4=[&](__m128i a,__m128i b){
     auto d=_mm_mullo_epi16(_mm_sub_epi16(b,a),_mm_set1_epi16(short(v.weight)));
     return _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_slli_epi16(a,8),d),_mm_set1_epi16(128)),8);
    };
    int i=0;
    auto zero=_mm_setzero_si128();
    for(;i+4<=width;i+=4){
     auto a=_mm_loadu_si128((const __m128i*)&rowA[i]);
     auto b=_mm_loadu_si128((const __m128i*)&rowB[i]);
     auto lo=mix4(_mm_unpacklo_epi8(a,zero),_mm_unpacklo_epi8(b,zero));
     auto hi=mix4(_mm_unpackhi_epi8(a,zero),_mm_unpackhi_epi8(b,zero));
     _mm_storeu_si128((__m128i*)(line+i),_mm_packus_epi16(lo,hi));
    }
    for(;i<width;i++)line[i]=lerp(rowA[i],rowB[i],v.weight);
   }
   blit(x,y,width,bot-y,output.data());
  };
  for(int y=first;y<h;y+=endRow-first==th?2*th:th){
   int bot=std::min(h,y+th),start=-1;
   for(int x=0;x<w;x+=tw){
    int end=std::min(w,x+tw);
    bool active=changed(x,y,end,bot);
    if(active&&start<0)start=x;
    if(!active&&start>=0){patch(start,y,x,bot);start=-1;}
   }
   if(start>=0)patch(start,y,w,bot);
  }
  };
  if(pair)pair->pass(th*2,bands);else bands(0,th*2);
  if(force||(!retained&&!windowOnly))previous=src;
  else{
   for(int y=0;y<576;y++)memcpy(&previous[4*y*sw],&src[4*y*sw],4*384);
   if(!windowOnly)for(int y=146;y<213;y++){
    int i=4*(y*sw+1050);
    memcpy(&previous[i],&src[i],4*67);
   }
  }
 }
};
