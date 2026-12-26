#pragma once
// Pixel-centered bilinear sampling, two 8-bit channels per multiply.
// Avoid relying on driver-specific HALFTONE quality and high per-pixel cost.
struct Scaler {
 struct Coord {int lo,hi;uint32_t weight;};
 std::vector<Coord> horizontal,vertical;
 std::vector<uint32_t> output,rowA,rowB;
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
 const void* sample(const june::Bytes& src,int sw,int sh,int w,int h){
  if(sw==w&&sh==h)return src.data();
  if((int)horizontal.size()!=w||(int)vertical.size()!=h){
   map(horizontal,sw,w);map(vertical,sh,h);
   rowA.resize(w);rowB.resize(w);output.resize(size_t(w)*h);
  }
  auto scan=[&](int j,std::vector<uint32_t>& dst){
   auto p=src.data()+size_t(j)*sw*4;
   for(int i=0;i<w;i++){auto q=horizontal[i];
    uint32_t a,b;memcpy(&a,p+4*q.lo,4);memcpy(&b,p+4*q.hi,4);
    dst[i]=lerp(a,b,q.weight);
   }
  };
  int last=-1;
  for(int y=0;y<h;y++){
   auto v=vertical[y];
   if(v.lo!=last){
    if(last>=0&&v.lo==last+1)rowA.swap(rowB);else scan(v.lo,rowA);
    scan(v.hi,rowB);last=v.lo;
   }
   auto line=output.data()+size_t(y)*w;
   for(int i=0;i<w;i++)line[i]=lerp(rowA[i],rowB[i],v.weight);
  }
  return output.data();
 }
};
