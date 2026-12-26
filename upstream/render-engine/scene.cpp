#include <bits/stdc++.h>
using namespace std;
using u8=unsigned char;
const int W=1672,H=941,N=W*H;
const double tau=6.283185307179586;
float sat(float x){return max(0.f,min(1.f,x));}
float smooth(float lo,float hi,float x){float f=sat((x-lo)/(hi-lo));return f*f*(3-2*f);}
struct P{
 float r=0,g=0,b=0;
 P operator+(P c)const{return {r+c.r,g+c.g,b+c.b};}
 P operator-(P c)const{return {r-c.r,g-c.g,b-c.b};}
 P operator*(float s)const{return {r*s,g*s,b*s};}
};
using Img=vector<P>;using Mask=vector<float>;
int id(int x,int y){return y*W+x;}
template<class T>T mix(T a,T b,float k){return a+(b-a)*k;}
template<class T>T at(const vector<T>& im,float x,float y){
 x=clamp(x,0.f,W-1.001f);y=clamp(y,0.f,H-1.001f);
 int a=x,b=y,i=id(a,b);
 return mix(mix(im[i],im[i+1],x-a),mix(im[i+W],im[i+W+1],x-a),y-b);
}
u8 toU8(float v){return clamp(int(v+.5f),0,255);}
float lin[256];u8 srgb[65536];
float L(float a){return lin[toU8(a)];}
P linear(P p){return {L(p.r),L(p.g),L(p.b)};}
float S(float x){return srgb[clamp(int(x*65535+.5f),0,65535)];}
P display(P q){return {S(q.r),S(q.g),S(q.b)};}
void init(){
 for(int i=0;i<256;i++){double x=i/255.;lin[i]=x<.04045?x/12.92:pow((x+.055)/1.055,2.4);}
 for(int i=0;i<65536;i++){double x=i/65535.;srgb[i]=toU8(255*(x<.0031308?x*12.92:1.055*pow(x,1/2.4)-.055));}
}
Img load(string path){
 ifstream f("cache/"+path+".rgb",ios::binary);
 vector<u8> raw(N*3);f.read((char*)raw.data(),raw.size());assert(f.gcount()==(int)raw.size());
 Img a(N);for(int i=0;i<N;i++)a[i]={(float)raw[3*i],(float)raw[3*i+1],(float)raw[3*i+2]};return a;
}
void save(string name,const Img& im,const Mask* alpha=nullptr){
 ofstream f("cache/"+name+".rgba",ios::binary);
 vector<u8> row(W*4);for(int y=0;y<H;y++){
 for(int x=0;x<W;x++){int i=id(x,y);P p=im[i];u8 a=alpha?toU8(255*(*alpha)[i]):255;
 row[4*x]=a?toU8(p.r):0;row[4*x+1]=a?toU8(p.g):0;row[4*x+2]=a?toU8(p.b):0;row[4*x+3]=a;}
 f.write((char*)row.data(),row.size());}
}
void matte(string key,const Mask& a){ofstream f("cache/"+key+".gray",ios::binary);for(float t:a)f.put(toU8(t*255));}
void poly(Mask& m,initializer_list<pair<float,float>> points,float opacity=1){
 vector<pair<float,float>> p(points);p.push_back(p[0]);
 for(int y=0;y<H;y++){vector<double> edges;
 for(int j=1;j<(int)p.size();j++){
 auto [u,v]=p[j-1];auto [x,z]=p[j];
 if((v<=y)!=(z<=y))edges.push_back(u+(x-u)*(y-v)/(z-v));}
 sort(edges.begin(),edges.end());for(int j=1;j<(int)edges.size();j+=2)
 for(int x=max(0,(int)ceil(edges[j-1]));x<min(double(W),edges[j]);x++)m[id(x,y)]=opacity;}
}
Mask blur(Mask m,int iterations){
 Mask b=m;
 while(iterations--){
 for(int i=1;i<N-1;i++)if(i%W!=0&&i%W!=W-1)b[i]=(m[i-1]+2*m[i]+m[i+1])*.25;
 for(int i=W;i<N-W;i++)m[i]=(b[i-W]+2*b[i]+b[i+W])*.25;
 }return m;
}
Img original,repair,base,sky(N),leaf(N),cloth(N),room,irr(N),unlit;
Mask drape(N),glass(N),tree(N),cloud(N),plane(N),light(N),board(N),typeA(N),typeB(N);
struct Spot{int i;float x,y;int tag;};
vector<Spot> underSun;
void exterior(){
 // Restored far field and alpha mattes live on the 1672x941 paper coordinates.
 poly(drape,{{-2,21},{39,39},{39,66},{36,114},{37,156},{43,200},{62,259},{86,330},{108,403},{124,466},{128,501},{129,523},{128,529},{120,532},{115,513},{103,511},{85,517},{86,555},{69,563},{54,578},{38,588},{24,591},{0,592}});
 poly(drape,{{251,124},{313,155},{321,211},{331,295},{333,350},{339,401},{349,447},{361,494},{365,522},{357,531},{348,535},{345,524},{334,526},{321,542},{303,548},{298,525},{278,530},{263,382},{255,318},{255,230}});
 drape=blur(drape,2);base=original;
 for(int y=0;y<605;y++)for(int x=0;x<385;x++){
 int i=id(x,y);
 // Use the repaired image only under cloth, with clearance for a moving hem.
 float pad=x<152?1.f:x>236&&x<376&&y>120&&y<562?1.f:0.f;
 if(pad){
 float mx=0;for(int j=-5;j<=5;j+=2)for(int k=-6;k<=6;k+=2)mx=max(mx,drape[id(clamp(x+k,0,W-1),max(0,y+j))]);
 base[i]=mix(original[i],repair[i],mx);
 }
 if(x<289&&y<540&&y>35)base[i]=mix(base[i],repair[i],smooth(289,275,x)*smooth(540,515,y)*smooth(35,48,y));
 cloth[i]=original[i];
 }
 // The three mullions and the transom remain static; sky behind them is reconstructed across the gaps.
 for(int y=26;y<523;y++)for(int x=0;x<290;x++){
 int i=id(x,y);float top=42+.464f*x,bar=113+.395f*x,low=135+.370f*x;
 float h=x<120?smooth(120,117,x):x<202?smooth(136,138,x)*smooth(201,199,x):smooth(215,217,x)*smooth(280,278,x);
 float v=smooth(top+2,top+6,y)*max(smooth(bar-2,bar-6,y),smooth(low+4,low+8,y));
 glass[i]=h*v;
 float horizon=374-22*expf(-powf((x-145)*.019f,2));
 cloud[i]=smooth(horizon-3,horizon-19,y)*smooth(207,239,y);
 P a=base[i];
 float l=smooth(55,6,a.b-a.g)*smooth(236,201,a.b)*smooth(285,266,y)*smooth(277,233,y-.28f*x);
 if(y>364)l=smooth(0,27,a.g-a.b)*smooth(377,402,y);
 float gr=glass[i]*l;
 tree[i]=gr;
 leaf[i]=a*gr;
 sky[i]=y>364?mix(a,P{75,128,78},l):mix(a,P{56.f+.11f*y,131.f+.13f*y,246},sat(l*1.75f));
 }
 for(int y=200;y<380;y++)for(auto [a,b]:{pair{117,138},pair{198,218}})for(int x=a;x<=b;x++)
 sky[id(x,y)]=mix(sky[id(a-1,y)],sky[id(b+1,y)],smooth(a-1,b+1,x));
}
void sunlight(){
 poly(plane,{{440,239},{1315,239},{1315,502},{660,502},{657,435},{539,430},{539,483},{440,483}},1);
 board=plane;
 poly(plane,{{689,533},{924,533},{925,638},{709,638},{709,572},{688,572}},2);
 poly(plane,{{710,644},{927,644},{928,689},{709,689}},3);
 poly(plane,{{718,714},{922,714},{943,803},{969,830},{1013,938},{629,938},{688,804}},4);
 poly(plane,{{1551,414},{1670,414},{1670,601},{1551,601},{1551,546},{1584,546},{1584,477},{1551,477}},5);
 poly(plane,{{1555,269},{1669,248},{1669,410},{1656,410},{1656,277},{1556,306}},5);
 poly(plane,{{1556,312},{1562,311},{1562,405},{1556,405}},5);
 poly(plane,{{13,916},{176,820},{207,820},{117,905},{423,907},{496,820},{559,820},{499,920},{16,920}},6);
 poly(plane,{{1129,822},{1343,822},{1431,896},{1562,896},{1601,923},{1204,923}},7);
 poly(plane,{{352,744},{439,703},{639,703},{613,744}},8);
 poly(plane,{{9,731},{80,703},{308,703},{236,741},{10,741}},9);
 poly(plane,{{1043,705},{1108,705},{1149,737},{1220,737},{1186,705},{1291,705},{1361,741},{1068,741}},10);
 poly(plane,{{465,536},{658,536},{658,573},{465,573}},11);
 poly(plane,{{465,160},{678,160},{678,222},{465,222}},12);
 poly(plane,{{125,602},{234,602},{234,621},{125,621}},13);
 poly(plane,{{460,588},{544,588},{545,600},{460,600}},13);
 // Colour keys locate only existing direct sunlight. Recovered paint is deliberately local.
 Mask raw(N);
 for(int i=0;i<N;i++){
 int g=plane[i];if(!g)continue;P p=original[i];
 float v=0;
 if(g==1)v=smooth(17,60,p.r)*smooth(-10,10,p.g-p.b);
 if(g==2||g==4||g==12)v=smooth(g==12?198:155,216,p.r)*smooth(-46,9,p.r-p.b);
 if(g==3||g==11||g==13)v=smooth(144,220,p.g);
 if(g==5)v=smooth(182,222,p.r)*smooth(121,175,p.g);
 if(g>=6&&g<=10)v=smooth(198,243,p.g)*smooth(16,49,p.g-p.b);
 raw[i]=v;
 }
 light=blur(raw,3);unlit=base;
 // Distance to polygon boundary prevents a hard line inside brightly lit foreground desks.
 Mask dist(N,0);
 for(int i=W;i<N-W;i++){
   if(!plane[i])continue;
   float a=plane[i]==plane[i-1]?dist[i-1]:0;
   float b=plane[i]==plane[i-W]?dist[i-W]:0;
   dist[i]=1+min(a,b);
 }
 for(int i=N-W-1;i>=W;i--){
   if(!plane[i])continue;
   float a=plane[i]==plane[i+1]?dist[i+1]:0;
   float b=plane[i]==plane[i+W]?dist[i+W]:0;
   dist[i]=min(dist[i],1+min(a,b));
   light[i]*=smooth(0,plane[i]>=6&&plane[i]<=10?16:9,dist[i]);
 }
 for(int i=0;i<N;i++){
 int g=plane[i];if(!g)continue;
 auto p=linear(base[i]);float k=light[i];P cool;
 if(g==1)cool={.007f,.058f,.066f};
 else if(g==2)cool={.35f,.49f,.67f};
 else if(g==4)cool={.29f,.32f,.56f};
 else if(g==5)cool={.41f,.19f,.14f};
 else if(g==12)cool={.59f,.55f,.71f};
 else cool={.66f,.35f,.28f};
 P r=p-cool;r={max(0.f,r.r),max(0.f,r.g),max(0.f,r.b)};
 irr[i]=r*k;
 unlit[i]=display(p-irr[i]);
 if(dist[i]>1)underSun.push_back({i,float(i%W),float(i/W),g});
 }
}
void ink(Mask& a,int days){
 ifstream q("cache/"+to_string(days)+".txt");assert(q);vector<u8> px(1536*1536*4);
 ifstream("cache/type.rgba",ios::binary).read((char*)px.data(),px.size());
 int k;float left,top,w;
 while(q>>k>>left>>top>>w){
 for(int y=top;y<=top+w;y++)for(int x=left;x<=left+w;x++){
 float sum=0;
 for(int j=0;j<5;j++)for(int i=0;i<5;i++){
 int xx=int((x-left+(i+.5f)/5)*384/w),yy=int((y-top+(j+.5f)/5)*384/w);
 if(xx>=0&&xx<384&&yy>=0&&yy<384)sum+=px[((xx+384*(k%4))+1536*(yy+384*(k/4)))*4+3];
 }
 a[id(x,y)]=max(a[id(x,y)],sum/(25*255));
 }}
}
void exportLayers(){
 save("interior",base);save("veil",cloth,&drape);save("slate",original,&board);save("branches",base,&tree);
 save("cumulus",sky,&cloud);save("cool-zone",unlit);
 Img pos(N),inkP(N,P{246,241,238});
 Mask tags(N);
 for(int i=0;i<N;i++){pos[i]=display(irr[i]);tags[i]=plane[i]/16.f;}
 save("sun-transfer",pos);save("chalk128",inkP,&typeA);save("chalk127",inkP,&typeB);
 matte("pane",glass);matte("direct",light);matte("cloth",drape);matte("surface",tags);
}
#include "wind.h"
#include "silk.h"
void compose(Img& frame,double theta,int mode){
 Wind wind(theta);float t=theta;frame=base;
 // Small independent response of the trailing vine, tethered to its pot.
 for(int y=255;y<502;y++)for(int x=335;x<404;x++){
  float k=smooth(335,349,x)*smooth(404,387,x)*smooth(255,342,y)*smooth(502,480,y);
  float dx=k*(1.55f*hem[1].read(wind.time-.39f)+.66f*sin(t*3-.022f*y));
  P p=base[id(x,y)],r=at(base,x-dx,y);
  float green=smooth(-5,16,max(p.g-p.b,r.g-r.b))*smooth(-24,0,max(p.g-p.r,r.g-r.r));
  frame[id(x,y)]=mix(p,r,green);
 }
 // Refract the wind separately at different heights. No camera transform.
 for(int y=37;y<518;y++)for(int x=0;x<283;x++){
 int i=id(x,y);float g=glass[i];if(g<=0)continue;
 float ox=wind.leafX(x,y),oy=(.71f+wind.force*1.22f)*sin(t*4-y*.033f+x*.016f)+.59f*wind.c;
 if(y>364){ox*=.53f;oy*=.68f;}
 float pad=min(abs(x-127.f),abs(x-208.f));
 float cloudX=(8.2f*wind.a+1.8f*sin(2*t+.37f))*(.105f+.895f*smooth(8,36,pad));
 float cloudY=1.52f*wind.b;
 P bg=mix(sky[i],at(sky,clamp(x-cloudX,1.f,278.f),y-cloudY),cloud[i]);
 float alp=at(tree,x-ox,y-oy);
 P m=at(leaf,x-ox,y-oy);float k=1+.018f*wind.b+.036f*wind.force;
 P composite=bg*(1-alp)+m*k;
 // hide the occluded seams between each leaf spray and its mullion
 float seam=g*smooth(7,18,pad)*smooth(42+.464f*x,56+.464f*x,y)*smooth(518,491,y);
 float border=smooth(0,12,abs(y-125-.38f*x)-10);
 frame[i]=mix(base[i],composite,seam*border);
 }
 for(int k=0;k<2;k++)textile(frame,wind,k);
 if(mode==-1)return;
 // Move only a fraction of the keyed illumination. Receiver tags keep strips on their own surfaces.
 for(auto s:underSun){
 int i=s.i;float x=s.x,y=s.y;int j=s.tag;
 bool flat=j==3||j==4||(j>=6&&j<=10);
 float u=x*.038f+y*(flat?.145f:-.072f)+j*1.7f;
 float q=sin(2*t-u*.72f+.23f)+.54f*sin(3*t+.44f*u);
 float d=wind.leafX(x*.68f,y*.65f)*1.43f+1.36f*wind.b+q*1.48f;
 float dy=(flat?.22f:.54f)*d+1.95f*sin(2*t+x*.026f-j*.72f);
 
 float ripple=.5f+.5f*sin(u+.54f*sin(t+u)+1.38f*wind.a+.61f*q);
 // Transport captured irradiance, never painted lines. Limit travel on the inlaid wood.
 float movable=(j==1?.88f:j==2||j==5?.69f:flat?.48f:.33f);
 float near=at(plane,x-d,y-dy);
 movable*=smooth(.9f,0,fabsf(near-j));
 P shifted=at(irr,x-d,y-dy);
 float flicker=1.027f-(.22f+.15f*wind.force)*ripple*ripple-.075f*wind.force;
 if(j==1&&x>718&&y>462)movable*=smooth(476,462,y);
 P p=linear(base[i])-irr[i]+mix(irr[i],shifted,movable)*flicker;
 frame[i]=display(p);
 }
 // A few dust specks in the slant of the light, away from the writing.
 for(int n=0;n<31;n++){
 float h=n*13.177f;float x=92+fmod(n*71.821,674.)+11*sin(t+h)+3*wind.b+8*wind.force;
 float y=54+fmod(n*43.7,326.)+.42f*x+10*cos(t+h)+3.2f*sin(2*t+.6f*h);
 if(x>620&&y<469)continue;
 float u=.14f+.11f*sin(2*t-h);float size=.57f+.4f*sin(n*7.2f);
 for(int b=int(y)-3;b<=y+3;b++)for(int a=int(x)-3;a<=x+3;a++){
 float r=(a-x)*(a-x)+(b-y)*(b-y);
 int i=id(a,b);frame[i]=mix(frame[i],P{255,244,209},u*exp(-r/(.42f+size*size)));
 }}
 if(mode){
 float k=mode==2?smooth(0.41,.49,theta/tau)*(1-smooth(.83,.91,theta/tau)):0;
 for(int y=245;y<469;y++)for(int x=616;x<1142;x++){
 int i=id(x,y);float a=mix(typeA[i],typeB[i],k);if(!a)continue;
 float sun=light[i]*sat((frame[i].r-28)/150);
 P chalk=mix(P{245,240,239},P{255,247,210},sun);
 frame[i]=mix(frame[i],chalk,a);
 }}
}
void stream(const Img& scene){
 vector<u8> bytes(N*3);
 for(int i=0;i<N;i++){auto p=scene[i];bytes[3*i]=toU8(p.r);bytes[3*i+1]=toU8(p.g);bytes[3*i+2]=toU8(p.b);}
 fwrite(bytes.data(),1,bytes.size(),stdout);
}
int main(int argc,char**argv){
 init();original=load("clean-study-02");repair=load("window-repair");
 exterior();recover();dynamics();sunlight();ink(typeA,128);ink(typeB,127);
 Img frame;
 if(argc==1){
 exportLayers();
 for(int n:{0,60,90,120,143,161,180,225,270,323,370,449,450}){compose(frame,(n%frames)*tau/frames,1);save("sample"+to_string(n),frame);}
 compose(frame,0,0);save("blank",frame);
 }else{
 if(argc==2){
 cout<<"frame,pressure,leftMid,leftX,leftUp,leftEdge,leftAnchor,leftMinJ,rightMid,rightX,rightUp,rightEdge,rightAnchor,rightMinJ\n";
 for(int n=0;n<=frames;n++){compose(frame,tau*(n%frames)/frames,-1);cout<<n<<","<<pressure(float(n)/FPS);for(auto k:stats)cout<<","<<k.middle<<","<<k.dx<<","<<k.dy<<","<<k.maxX<<","<<k.anchor<<","<<k.minJ;cout<<"\n";}
 return 0;
 }
 int mode=atoi(argv[1]),start=atoi(argv[2]),end=atoi(argv[3]);
 for(int n=start;n<end;n++){compose(frame,tau*(n%frames)/frames,mode);stream(frame);}
 }
}
