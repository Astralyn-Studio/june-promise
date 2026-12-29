#include "../src/adaptive.hpp"
#include <cassert>
#include <cstdio>
int main(){
 Governor g;g.reset(2);
 auto run=[&](int seconds,bool slow,bool rates=true){
  double dt=slow?.05:1./30;
  for(int i=0;i<seconds*(slow?20:30);++i)
   if(g.sample(dt,slow?.046:.010,30,rates))
    printf("time=%.2f step=%d level=%d cap=%d\n",g.age,g.step,g.level(),g.limit());
 };
 run(11,true);assert(!g.step);g.interrupt();run(10,true);assert(!g.step);
 g.sample(3600,0,30,true);run(15,true);assert(g.step==1&&g.level()==2);
 run(15,true);assert(g.step==1);run(8,true);assert(g.level()==1);
 run(40,false);assert(g.level()==1);run(15,false);assert(g.level()==2);
 run(25,true);assert(g.level()==1);run(75,false);assert(g.level()==1);
 run(115,false);assert(g.level()==2);
 g.reset(2,5);assert(g.limit()==15);g.reset(0,99);assert(!g.step);
 run(115,true,false);assert(g.step==1&&g.limit()==30);
 run(70,true);assert(g.limit()==15);
 g.reset(1);run(60,false);assert(g.calibrated&&!g.step);
 puts("PASS overload, headroom, cooldown, interrupted samples, invalid cache, fixed rate, low load");
}
