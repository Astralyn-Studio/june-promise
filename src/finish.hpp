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
 bool refresh=true,wasShader=false;
 uint64_t previousRevision=0;
 std::vector<View> updates;
 float previousOpacity=-1;
 float previousFade=-1;
 int generation=-1;
 static int level(int w,int h,int setting){
  if(setting==4)return 0;
  if(setting)return setting-1;
  auto v=fit(w,h);
  return v.w>2560?2:v.w>1920?1:0;
 }
 void configure(const Film& f,int l){
  if(lastLevel==l)return;
  lastLevel=-1;
  if(l<2&&width>(l?2560:1920)){
   Bytes().swap(detail);Bytes().swap(under);Bytes().swap(canvas);
  }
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
  under.resize(canvas.size());lastLevel=l;
  // Cached dots are byte offsets into the old canvas. Never crossfade
  // those offsets after a resize or an AC/battery quality change.
  chalk.ink.clear();prior.ink.clear();refresh=true;generation=-1;
 }
 // Shade each bead at output resolution against the undisturbed pane.
 // The long axis grows with slip speed. Both ray taps stay inside the glass.
 static void beads(const Atmosphere& stage,const Sky& s,const Bytes& scene,Bytes& dest,int w,int h){
  const auto& pane=stage.pane;
  float sx=W/float(w),sy=H/float(h);
  float gloss=.34f+.59f*s.light+.17f*s.lamp;
  C sparkle=mix(C{204,229,250},C{255,220,165},s.deep*s.lamp);
  auto layer=[&](const std::vector<Drop>& drops,float alpha){
  for(auto drop:drops){
   float rx=drop.r,ry=rx*(1.09f+.55f*sm(4,85,drop.v));
   float luster=gloss*(.84f+.16f*sinf(drop.x));
   float slant=.09f*sinf(drop.x);
   int left=int((drop.x-rx-1)/sx),right=int((drop.x+rx+1)/sx);
   int top=int((drop.y-ry-1)/sy),bottom=int((drop.y+ry+1)/sy);
   for(int y=std::max(0,top);y<=bottom;y++)for(int x=std::max(0,left);x<=right;x++){
    float u=(x+.5f)*sx,v=(y+.5f)*sy;
    float a=(u-drop.x)/rx,b=(v-drop.y)/ry;
    a+=slant*b*b;
    float d=a*a*(1-.13f*b)+b*b;
    if(d>1.15f||!pane.paneWet(int(u),int(v),stage.open))continue;
    int tx=int(drop.x-1.4f*rx*a),ty=int(drop.y-1.5f*ry*b);
    if(!pane.paneWet(tx,ty,stage.open)){tx=int(u);ty=int(v);}
    auto pixel=&dest[4*(y*w+x)];
    C lens=read(&scene[4*(ty*W+tx)]);
    float lip=sm(.46f,.99f,d);
    float glint=sm(.106f,.008f,(a+.31f)*(a+.31f)+(b+.49f)*(b+.49f));
    float arc=sm(.4f,.8f,b)*sm(1.1f,.67f,d);
    C color=lens*(.78f+.16f*b-.28f*lip)+sparkle*((glint+.49f*arc+.07f)*luster);
    float mask=sat((1.09f-d)*rx*.74f/sx)*sm(.45f,1.1f,rx);
    write(pixel,mix(read(pixel),color,mask*alpha));
   }
  }
  };
  if(pane.residue>0)layer(pane.fadingDrops,pane.residue);
  layer(pane.drops,1.f);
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
   float twist=mix(pane.twist[j],pane.twist[j+1],v-j);
   uint8_t pixel[4];
   write(pixel,pane.fabric*(.968f+.0018f*dx+.049f*twist));
   uint32_t tint;
   memcpy(&tint,pixel,4);
   // Fixed-point subpixel samples along each deformed scanline.
   int py=int((v+dy*.34f)*(1322.f/GH)*65536);
   int step=int((dy*.0023f+.024f*twist)*sx*(1322.f/GH)*65536);
   float stride=(1.f+.045f*twist)*(882.f/GW);
   int xstep=int(sx*stride*65536+.5f);
   int cursor=int(-dx*stride*65536);
   int tether=int(1/(.014f*sx));
   for(int x=0;x<count;x++,py+=step){
    float u=x*sx;
    int px=x<tether?int((u-dx*u*.014f)*stride*256):(cursor+x*xstep)>>8;
    if(unsigned(px)>=881*256||unsigned(py)>=1321*65536)continue;
    auto row=&f.cloth[(py>>16)*882+(px>>8)];
    if(!(row[0]|row[1]|row[882]|row[883]))continue;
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
  for(int i=0;i<380;i+=stage.pane.economy?2:1){
   float x=25+270*hash(i,48);
   float y=i<235?249-.33f*x+16*sinf(x*.06f)+32*(hash(i,47)-.5f):472+22*sinf(x*.043f)+45*(hash(i,49)-.5f);
   if(!glassAt(int(x),int(y))||!stage.pane.leafEdge[int(y)*GW+int(x)])continue;
   float growth=sm(hash(i,16)-.19f,hash(i,16)+.08f,.27f+.73f*s.season);
   float len=(2.4f+5*hash(i,23))*scale*growth;
   if(len<1)continue;
   float motion=sinf(stage.air*(.72f+.45f*hash(i,77))+x*.037f+y*.054f);
   float angle=hash(i,37)*3.14f+wind*motion*.12f;
   float dx=cosf(angle),dy=sinf(angle);
   float branch=sinf(stage.air*.56f+int(x/65)*.82f);
   float cx=(x+(motion+.83f*branch)*wind)*scale,cy=(y+(motion*.58f+.46f*branch)*wind)*scale;
   C green=mix(C{82,112,67},C{208,226,91},hash(i,99))*s.hemi;
   green=green*(1-.34f*stage.field.wet-.19f*weather.cloud)+C{14,3,3}*(1-s.season);
   // Bound a rotated lanceolate leaf by its support along both axes.
   float halfX=len*(fabsf(dx)+.38f*fabsf(dy)),halfY=len*(fabsf(dy)+.38f*fabsf(dx));
   for(int b=int(cy-std::min(len,halfY));b<=int(cy+std::min(len,halfY));b++)for(int a=int(cx-std::min(len,halfX));a<=int(cx+std::min(len,halfX));a++){
    float along=((a-cx)*dx+(b-cy)*dy)/len;
    float across=((b-cy)*dx-(a-cx)*dy)/len;
    float d=(.38f*(1-along*along)-fabsf(across))*len;
    if(d<=0||!glassAt(int(a/scale),int(b/scale)))continue;
    auto p=&canvas[4*(b*width+a)];
    float shade=.76f+.27f*sm(0,1,d)+.12f*sm(-.04f,.04f,across);
    C col=green*shade+C{21,24,14}*(sm(.065f,0,fabsf(across))*s.light);
    write(p,mix(read(p),col,sat(d)*(.75f-.25f*weather.cloud)));
   }
  }
 }
 // Dust in the near reveal only, inside the always-restored pane patch.
 // Daylight and the sun's visibility both gate the glints.
 void motes(const Atmosphere& stage,const Sky& s){
  if(stage.pane.economy||!stage.pane.particles||s.direct<=0||stage.rays.empty())return;
  const float t=float(fmod(stage.elapsed,3600.)),scale=width/float(W);
  for(int i=0;i<30;++i){
   float p=fmodf(hash(i,34)+t*(.023f+.018f*hash(i,8)),1.f);
   float x=237+113*hash(i,25)+14*sinf(i+t*.32f);
   float y=217+226*hash(i,77)+69*p+6*cosf(i+t*.49f);
   float alpha=s.direct*sm(0,.23f,p)*sm(1,.72f,p);
   float radius=scale*(.35f+.62f*hash(i,57));
   int cx=int(x*scale),cy=int(y*scale);
   for(int b=-3;b<=3;b++)for(int a=-3;a<=3;a++){
    float k=sat(radius+.4f-sqrtf(a*a+b*b));
    if(k<=0)continue;
    auto dst=&canvas[((cy+b)*width+cx+a)*4];
    write(dst,mix(read(dst),C{255,244,198},.61f*k*alpha));
   }
  }
 }
 void compose(const Film& film,Atmosphere& stage,const Sky& sky,const Bytes& light,
              int day,const Options& opt,int revision,float fade,float opacity,bool shader=false){
  if(wasShader!=shader){refresh=true;wasShader=shader;}
  if(revision!=generation){
   prior=std::move(chalk);
   chalk.build(film,day,opt,width,height);
   generation=revision;
   refresh=true;
  }
  meter::mark(6);
  updates.clear();
  bool repaint=refresh||previousFade!=fade||previousOpacity!=opacity;
  std::mutex changed;
  scaler.sample(light,W,H,width,height,refresh,[&](int x,int y,int w,int h,const void* patch){
   int edge=width*384/W,base=height*576/H;
   // Only submit the part outside the fabric rectangle. Otherwise a wide
   // tile spanning the window is copied to GDI twice on every update.
   {
   std::lock_guard<std::mutex> lock(changed);
   if(x<1200*width/W&&x+w>560*width/W&&y<506*height/H&&y+h>211*height/H)repaint=true;
   if(x+w>edge&&y<base)
    updates.push_back({std::max(x,edge),y,x+w-std::max(x,edge),std::min(h,base-y)});
   if(y+h>base)updates.push_back({x,std::max(y,base),w,y+h-std::max(y,base)});
   }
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
     int k=i;
     for(;k+4<=std::min(w,i+16);k+=4){
      // Four BGRA pixels. Preserve integer truncation toward zero when
      // scaling signed detail. Gain and change fit in 16-bit lanes.
      auto zero=_mm_setzero_si128();
      auto pixels=_mm_loadu_si128((const __m128i*)(src+4*k));
      auto green=_mm_and_si128(_mm_srli_epi32(pixels,8),_mm_set1_epi32(255));
      auto g=_mm_packs_epi32(green,zero);
      auto gain=_mm_min_epi16(_mm_set1_epi16(256),_mm_add_epi16(_mm_set1_epi16(60),_mm_slli_epi16(g,1)));
      int word;memcpy(&word,relief+k,4);
      auto delta=_mm_sub_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(word),zero),_mm_set1_epi16(128));
      auto d=_mm_mullo_epi16(delta,gain);
      d=_mm_srai_epi16(_mm_add_epi16(d,_mm_srli_epi16(_mm_srai_epi16(d,15),8)),8);
      auto two=_mm_unpacklo_epi16(d,d);
      auto mask=_mm_set_epi16(0,-1,-1,-1,0,-1,-1,-1);
      auto lo=_mm_add_epi16(_mm_unpacklo_epi8(pixels,zero),_mm_and_si128(mask,_mm_unpacklo_epi32(two,two)));
      auto hi=_mm_add_epi16(_mm_unpackhi_epi8(pixels,zero),_mm_and_si128(mask,_mm_unpackhi_epi32(two,two)));
      _mm_storeu_si128((__m128i*)(dst+4*k),_mm_packus_epi16(lo,hi));
     }
     for(;k<std::min(w,i+16);k++){
      int change=int(relief[k])-128;
      int gain=std::min(256,60+src[4*k+1]*2);
      change=change*gain/256;
      for(int c=0;c<3;c++)dst[4*k+c]=uint8_t(std::clamp(src[4*k+c]+change,0,255));
      dst[4*k+3]=0;
     }
    }
    src+=4*w;
    if(x+w>width*384/W||j>=height*576/H)memcpy(&canvas[4*(j*width+x)],dst,w*4);
   }
  },width>=2560?&stage.pair:nullptr,previousRevision==stage.revision,shader);
  previousRevision=stage.revision;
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
  if(repaint&&!shader&&(!chalk.ink.empty()||!prior.ink.empty()))restore(560,211,1200,506);
  meter::mark(7);
  canopy(stage,sky);
  meter::mark(8);
  beads(stage,sky,light,canvas,width,height);
  motes(stage,sky);
  meter::mark(9);
  if(shader)return;
  cloth(film,stage.pane,canvas,width,height,stage.pair);
  meter::mark(10);
  if(!repaint)return;
  if(fade<1)prior.draw(canvas,(1-fade)*opacity);
  chalk.draw(canvas,fade*opacity);
  if(fade>=1)prior.ink.clear();
 }
};
}
