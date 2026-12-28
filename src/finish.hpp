#pragma once
#include "pudong.hpp"
#include "scaler.hpp"
namespace june::light {
// Reconstruct only changed tiles. Keep the background behind the moving cloth
// and behind the ink pristine, including during a midnight crossfade.
struct Finish {
 Scaler scaler;
 Bytes detail,canvas,under;
 Chalk chalk,prior;
 int width=0,height=0,lastLevel=-1;
 bool refresh=true;
 std::vector<View> updates;
 float previousOpacity=-1;
 float previousFade=-1;
 int generation=-1;
 static int level(int w,int h,int setting){
  if(setting)return setting-1;
  auto v=fit(w,h);
  return v.w>2560?2:v.w>1920?1:0;
 }
 void configure(const Film& f,int l){
  if(lastLevel==l)return;
  lastLevel=l;
  width=l==2?3840:l==1?2560:1920;
  height=width*9/16;
  detail.assign(width*height,128);
  if(f.details[l].count)Film::unpack(f.details[l],detail);
  for(int j=0;j<height;j++)for(int i=0;i<width;i++){
   int u=i*W/width,v=j*H/height;
   // Keep moving silhouettes free of detail from the plate.
   if(glassAt(u,v)||(v>=144&&v<=214&&u>=1050&&u<=1117))detail[j*width+i]=128;
  }
  canvas.resize(width*height*4);
  under.resize(canvas.size());
  refresh=true;generation=-1;
 }
 static void cloth(const Film& f,const Glazing& pane,Bytes& dest,int w,int h,JunePair& pair){
  if(f.cloth.empty())return;
  const float sx=float(W)/w,sy=float(H)/h;
  pair.pass(int(575/sy),[&](int first,int end){
  for(int y=first;y<end;y++){
   float v=y*sy;
   int j=int(v);
   float dx=mix(pane.offsetX[j],pane.offsetX[j+1],v-j);
   float dy=mix(pane.offsetY[j],pane.offsetY[j+1],v-j);
   int count=int(std::min(381.f,40.f+.63f*v+std::max(0.f,dx)+sm(320,418,v)*80.f)/sx);
   uint8_t pixel[4];
   write(pixel,pane.fabric*(.98f+.002f*dx));
   uint32_t tint;
   memcpy(&tint,pixel,4);
   // Fixed-point subpixel samples along each deformed scanline.
   int py=int((v+dy*.34f)*(1322.f/GH)*65536);
   int step=int(dy*.0023f*sx*(1322.f/GH)*65536);
   for(int x=0;x<count;x++,py+=step){
    float u=x*sx;
    int px=int((u-dx*std::min(1.f,u*.014f))*(882.f/GW)*256);
    if(unsigned(px)>=881*256||unsigned(py)>=1321*65536)continue;
    auto row=&f.cloth[(py>>16)*882+(px>>8)];
    int fx=px&255,fy=(py>>8)&255;
    int top=256*row[0]+fx*(row[1]-row[0]);
    int bot=256*row[882]+fx*(row[883]-row[882]);
    int alpha=(256*top+fy*(bot-top)+32768)>>16;
    if(alpha){
     auto p=&dest[4*(y*w+x)];
     uint32_t rgb;
     memcpy(&rgb,p,4);
     rgb=Scaler::lerp(rgb,tint,alpha);
     memcpy(p,&rgb,4);
    }
   }
  }
  });
 }
 // Small lanceolate leaf clusters sprout at the edge of the painted canopy.
 // The branches retain an evergreen core in January.
 void canopy(const Atmosphere& stage,const Sky& s){
  float scale=width/float(W);
  const auto& weather=stage.field.v;
  float wind=std::min(3.5f,weather.wind*.52f)*stage.force;
  for(int i=0;i<380;i++){
   float x=25+270*hash(i,48);
   float y=i<235?249-.33f*x+16*sinf(x*.06f)+32*(hash(i,47)-.5f):472+22*sinf(x*.043f)+45*(hash(i,49)-.5f);
   if(!glassAt(int(x),int(y))||!stage.pane.leafEdge[int(y)*GW+int(x)])continue;
   float growth=sm(hash(i,16)-.19f,hash(i,16)+.08f,.27f+.73f*s.season);
   float len=(2.4f+5*hash(i,23))*scale*growth;
   if(len<1)continue;
   float motion=sinf(stage.air*(.72f+.45f*hash(i,77))+x*.037f+y*.054f);
   float angle=hash(i,37)*3.14f+wind*motion*.12f;
   float dx=cosf(angle),dy=sinf(angle);
   float cx=(x+motion*wind)*scale,cy=(y+motion*.58f*wind)*scale;
   C green=mix(C{82,112,67},C{208,226,91},hash(i,99))*s.hemi;
   green=green*(1-.34f*stage.field.wet-.19f*weather.cloud)+C{14,3,3}*(1-s.season);
   for(int b=int(cy-len);b<=cy+len;b++)for(int a=int(cx-len);a<=cx+len;a++){
    if(!glassAt(int(a/scale),int(b/scale)))continue;
    float along=((a-cx)*dx+(b-cy)*dy)/len;
    float across=((b-cy)*dx-(a-cx)*dy)/len;
    float d=(.38f*(1-along*along)-fabsf(across))*len;
    if(d<=0)continue;
    auto p=&canvas[4*(b*width+a)];
    float shade=.76f+.27f*sm(0,1,d)+.12f*sm(-.04f,.04f,across);
    C col=green*shade+C{21,24,14}*(sm(.065f,0,fabsf(across))*s.light);
    write(p,mix(read(p),col,sat(d)*.84f));
   }
  }
 }
 void compose(const Film& film,Atmosphere& stage,const Sky& sky,const Bytes& light,
              int day,const Options& opt,int revision,float fade,float opacity){
  if(revision!=generation){
   prior=std::move(chalk);
   chalk.build(film,day,opt,width,height);
   generation=revision;
   refresh=true;
  }
  updates.clear();
  scaler.sample(light,W,H,width,height,refresh,[&](int x,int y,int w,int h,const void* patch){
   if(x+w>width*384/W||y+h>height*576/H)updates.push_back({x,y,w,h});
   auto src=(const uint8_t*)patch;
   for(int j=y;j<y+h;j++){
    auto dst=&under[4*(j*width+x)];
    auto relief=&detail[j*width+x];
    // Most moving landscape rows have no static detail. Copy a run
    // directly instead of multiplying a zero residual for every channel.
    for(int i=0;i<w;i+=16){
     if(i+16<=w){
      auto values=_mm_loadu_si128((const __m128i*)(relief+i));
      if(_mm_movemask_epi8(_mm_cmpeq_epi8(values,_mm_set1_epi8(-128)))==65535){
       memcpy(dst+4*i,src+4*i,64);
       continue;
      }
     }
     for(int k=i;k<std::min(w,i+16);k++){
      int change=int(relief[k])-128;
      int gain=std::min(256,60+src[4*k+1]*2);
      change=change*gain/256;
      for(int c=0;c<3;c++)dst[4*k+c]=uint8_t(std::clamp(src[4*k+c]+change,0,255));
     }
    }
    src+=4*w;
    if(x+w>width*384/W||j>=height*576/H)memcpy(&canvas[4*(j*width+x)],dst,w*4);
   }
  });
  if(refresh||previousFade!=fade||previousOpacity!=opacity){
   int left=560*width/W,top=211*height/H;
   updates.push_back({left,top,1200*width/W-left,506*height/H-top});
  }
  previousFade=fade;previousOpacity=opacity;
  updates.push_back({0,0,384*width/W,576*height/H});
  refresh=false;
  auto restore=[&](int left,int top,int right,int bottom){
   int x=left*width/W,bytes=(right*width/W-x)*4;
   for(int j=top*height/H;j<bottom*height/H;j++){
    int at=4*(j*width+x);
    memcpy(&canvas[at],&under[at],bytes);
   }
  };
  restore(0,0,384,576);
  restore(560,211,1200,506);
  canopy(stage,sky);
  cloth(film,stage.pane,canvas,width,height,stage.pair);
  if(fade<1)prior.draw(canvas,(1-fade)*opacity);
  chalk.draw(canvas,fade*opacity);
 }
};
}
