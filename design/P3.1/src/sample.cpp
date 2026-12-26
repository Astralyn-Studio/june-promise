// Sample the exact Shanghai model shipped in the P2 tag. Time axis in minutes.
#include "sun.hpp"
#include <cstdio>
int main(){
    const double start=1813507200.; // 2027-06-21 00:00:00 +08
    sun::Day day(start);
    auto minute=[start](double utc){return (utc-start)/60.;};
    printf("const sun = {rise:%.6f,set:%.6f,noon:%.6f,dawn:%.6f,dusk:%.6f,points:[\n",
      minute(day.rise),minute(day.set),minute(day.transit),minute(day.dawn),minute(day.dusk));
    for(int i=0;i<=1440;++i){
        auto p=sun::position(start+60.*i);
        printf("[%.6f,%.6f],",p.alt,p.az);
    }
    puts("]};");
}
