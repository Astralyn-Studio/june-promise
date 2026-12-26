#pragma once
namespace june::light {
// Keep the painted wood rim, numeral ring and center pin.
inline void hands(Bytes& out,double utc,const Sky& sky){
 double mins=sun::cycle(utc/60.+480.,720.);
 float mh=float(mins*2*3.141592653589793/60),hh=mh/12;
 float sx[2]={sinf(hh),sinf(mh)},sy[2]={-cosf(hh),-cosf(mh)};
 for(int y=149;y<206;y++)for(int x=1057;x<1115;x++){
  float dx=x-1085.2f,dy=y-177.2f;
  float dist=sqrtf(dx*dx+dy*dy);if(dist>28.6f)continue;
  uint8_t* p=&out[4*(y*W+x)];
  C c=read(p);
  float old=sm(28.1f,25.2f,dist)*sm(6,1.9f,std::abs(dy+.63f*std::abs(dx)));
  if(dist<5)old=1;
  if(old>0){
   auto plate=read(&out[4*((177+int(dist*.70))*W+1085)]);
   if(dist<8)plate=read(&out[4*(187*W+1085)]);
   c=mix(c,plate,old);
  }
  for(int i=0;i<2;i++){
   float len=dx*sx[i]+dy*sy[i],w=std::abs(dx*sy[i]-dy*sx[i]);
   float a=sm((i?25.6f:20.f)+.6f,i?24.8f:19.f,len)*sm(-3,-2,len)*sm(2.1f-i*.42f,.68f-i*.34f,w);
   c=mix(c,C{13,23,47},a);
  }
  c=mix(c,C{10,22,42},sm(3.3f,2,dist));
  c=mix(c,C{203,116,54}*(.5f+.5f*sky.light),sm(1.92f,.7f,dist));
  write(p,c);
 }
}
}
