#include "../src/core.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <cstdio>
using namespace june;
int main(){
 assert(days(0,0)==-1&&dateSerial(20260229)<0&&dateSerial(21000229)<0);
 assert(days(19700102,57599)==1&&days(19700102,57600)==0);
 int d,n,count=0;long long t;
 while(std::cin>>d>>t>>n){assert(days(d,t)==n);count++;}
 assert(count>20000);
 for(int w=320;w<=7680;w+=53)for(int h=180;h<=4320;h+=71){
  auto q=fit(w,h);assert(q.x>=0&&q.y>=0&&q.w+q.x<=w&&q.h+q.y<=h);
  assert(abs(q.w*9-q.h*16)<=8);assert(q.w==w||q.h==h);
 }
 printf("%d Shanghai date parity checks against A.1 JavaScript and %d fit tests passed.\n",count,((7680-320)/53+1)*((4320-180)/71+1));
}
