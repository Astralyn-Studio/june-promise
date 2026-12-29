#pragma once
#include <algorithm>
#include <cmath>
// Budgets use work and completion intervals separately. Discard long
// message-loop gaps; don't count a sleeping renderer as spare capacity.
struct Governor {
 int ceiling=0,step=0;
 double settling=2,busy=0,spare=0,window=0,work=0,age=0,lastRise=-1000,retry=0;
 int frames=0,changes=0;
 bool calibrated=false;
 int level()const{return std::max(0,ceiling-std::max(0,step-1));}
 int limit()const{return step<=ceiling+1?30:step==ceiling+2?20:15;}
 void clear(){window=work=0;frames=0;}
 void interrupt(){clear();busy=spare=0;settling=2;}
 void reset(int top,int saved=-1){
  *this=Governor{};ceiling=top;
  if(saved>=0&&saved<=top+3){step=saved;calibrated=true;}
 }
 bool sample(double dt,double cost,int fps,bool autoRate){
  if(!(dt>0&&dt<=.5&&cost>=0&&cost<=.5&&fps>0)){interrupt();return false;}
  age+=dt;
  if(settling>0){settling-=dt;return false;}
  window+=dt;work+=cost;++frames;
  if(window<1)return false;
  double load=work*fps/frames,pace=window*fps/frames,span=window;
  clear();
  if(age>=6)calibrated=true;
  bool slow=load>1.02||(pace>1.12&&load>.72);
  bool fast=load<.51&&pace<1.07;
  busy=slow?busy+span:0;spare=fast?spare+span:0;
  int before=step;
  if(busy>=12&&step<ceiling+1+(autoRate?2:0)){
   ++step;
   if(age-lastRise<60)retry=age+180;
  }else if(step&&spare>=45&&age>=retry){
   --step;lastRise=age;
  }
  if(step==before)return false;
  ++changes;interrupt();settling=8;return true;
 }
};
