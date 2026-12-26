#include "lighting.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
using namespace june;
int main(int argc,char**argv){
 std::ifstream fin("build/solar.jpf",std::ios::binary|std::ios::ate);
 Bytes raw(fin.tellg());fin.seekg(0);fin.read((char*)raw.data(),raw.size());
 Film f(raw.data(),raw.size());light::Stage stage(f);Chalk ink;ink.build(f,128,Options{});
 int d=atoi(argv[1]);double start=atof(argv[2]),end=atof(argv[3]);int count=atoi(argv[4]);int lamps=argc>5?atoi(argv[5]):0,bearing=argc>6?atoi(argv[6]):180;
 Bytes output;
 for(int i=0;i<count;i++){
  double u=double(i)/std::max(1,count-1),hr=start+(end-start)*u;
  if(count>1&&start==0&&end==24){
    double x[]={0,.065,.25,.41,.55,.68,.875,1},y[]={0,4,7.25,10,14,16.8,19.65,24};
    int k=1;while(u>x[k])++k;
    hr=y[k-1]+(y[k]-y[k-1])*(u-x[k-1])/(x[k]-x[k-1]);
  }
  double t=86400.*dateSerial(d)-28800.+3600.*hr;
  auto sky=stage.render(f,output,t,bearing,lamps,i%450);
  ink.draw(output,.79f+.21f*sky.light+.11f*sky.lamp);
  fprintf(stderr,"%d,%.7f,%.3f,%d,%.4f\n",i,hr,sky.alt,(int)stage.rays.size(),sky.lamp);
  fwrite(output.data(),1,output.size(),stdout);
 }
}
