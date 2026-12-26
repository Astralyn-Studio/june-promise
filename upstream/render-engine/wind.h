// Time is in seconds. Periodicity is confined to this short screening.
constexpr int FPS=30,seconds=15,frames=seconds*FPS,hz=120,steps=seconds*hz;
float swell(float t,float from,float peak,float to){
 return smooth(from,peak,t)*smooth(to,peak,t);
}
float pressure(float t){
 t-=seconds*floorf(t/seconds);
 return .065f+.032f*sin(t*tau*3/seconds-.8)+.016f*sin(t*tau*7/seconds)+
  .26f*swell(t,.16,1.78,3.61)+.94f*swell(t,2.15,3.96,6.66)+
  .16f*swell(t,5.18,6.7,8.6)+.43f*swell(t,8.27,9.7,11.82)+.25f*swell(t,10.57,11.6,13.9);
}
struct Mode {
 float a[steps]{};
 void solve(float delay,float freq,float ratio){
  double s=0,v=0;
  for(int k=-3*steps;k<steps;k++){
   double p=pressure(k/float(hz)-delay);
   v+=((p-s)*freq*freq-2*ratio*freq*v)/hz;
   s+=v/hz;if(k>=0)a[k]=s;
  }
 }
 float read(float t) const{
  float x=t*hz;int k=floorf(x),u=(steps+k%steps)%steps;
  return mix(a[u],a[(u+1)%steps],x-k);
 }
} shoulder[2],hem[2],foliage;
void dynamics(){
 foliage.solve(.04,10,.68);
 for(int k=0;k<2;k++){
  shoulder[k].solve(.29*k,5.5-.6*k,.71);
  hem[k].solve(.36*k,3.35+.42*k,.49+.07*k);
 }
}
struct Wind{
 float t,a,b,c,time,force;
 Wind(float t):t(t),a(sin(t)),b(sin(2*t+.7f)),c(sin(3*t-.63f)),time(t*seconds/tau),force(foliage.read(time)){}
 float leafX(float x,float y){
 return (force-.19f)*(6.4f+1.96f*sin(.04f*x+.01f*y)) + (.48f+1.6f*force)*sin(7*t+x*.032f-y*.018f)+1.2f*sin(3*t+x*.021f+y*.012f);
 }
};
