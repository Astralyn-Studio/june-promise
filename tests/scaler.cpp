#include "../src/core.hpp"
#include "../src/scaler.hpp"
#include <cassert>
#include <cstdio>
using namespace june;
int main(){
 const int sw=1672,sh=941;
 Bytes input(sw*sh*4);
 for(unsigned i=0;i<input.size();++i)input[i]=(i*13+i/7919)%255;
 for(auto v:{fit(800,600),fit(1280,720),fit(1919,1079),fit(2560,1440),fit(3840,2160),fit(3440,1440),fit(1080,1920)}){
  Scaler dirty,reference;
  std::vector<uint32_t> got(v.w*v.h),expected(got.size());
  size_t count=0;
  auto draw=[&](Scaler& s,bool all,std::vector<uint32_t>& target){
   s.sample(input,sw,sh,v.w,v.h,all,[&](int x,int y,int w,int h,const uint32_t* data){
    if(!all)count+=w*h;
    for(int i=0;i<h;i++)memcpy(&target[(y+i)*v.w+x],data+w*i,w*4);
   });
  };
  draw(dirty,false,got);count=0;
  draw(dirty,false,got);assert(!count);
  for(int i=0;i<29;i++){int col=i*sw/29,row=i*sh/29;input[(col+sw*row)*4]^=123;}
  input[input.size()-2]^=89;
  draw(dirty,false,got);draw(reference,true,expected);
  assert(got==expected&&count<got.size());
  printf("%dx%d: identical pixels, %zu of %zu refreshed after sparse changes\n",v.w,v.h,count,got.size());
 }
}
