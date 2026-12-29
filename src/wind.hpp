#pragma once
namespace bell {
constexpr U white=0xffffff;
enum Key { Close=9, Live, Trial, Date, Clock, Timeline, Reset, Save, First, Clear, Exam, Show, Scale, PosX, PosY, Bearing, Compass, Animation, Full, Motion, Frost, Contrast, Fade, StartFull, Sample, RunDay, Back, More, Prev, Next, PrevYear, NextYear, Horizon, Preset=50, Lamp=55, Rate=60, Theme=65, Menu=70, Cal=100 };
struct Hit {int id;float x,y,w,h;};
struct Skin {U frost,ink,sub,accent,active,shine;float depth;};
constexpr Skin day{0xf8faf2,0x183543,0x38585e,0x146667,0x2d7777,0xf2fcff,.79};
constexpr Skin sunset{0xfff1e3,0x392332,0x6d454b,0x993f38,0xa74a41,0xffecca,.805};
constexpr Skin night{0x192343,0xfff7f2,0xe0d5df,0xffdfa6,0xffd6a4,0x40547c,.855};
Skin between(Skin a,Skin b,float t){
 return {blend(a.frost,b.frost,t),blend(a.ink,b.ink,t),blend(a.sub,b.sub,t),blend(a.accent,b.accent,t),blend(a.active,b.active,t),blend(a.shine,b.shine,t),a.depth+(b.depth-a.depth)*t};
}
int cnDate(double utc){
 time_t u=time_t(utc+28800);tm d{};gmtime_s(&d,&u);return (d.tm_year+1900)*10000+100*(d.tm_mon+1)+d.tm_mday;
}
int cnMinute(double u){return int((u-sun::midnight(u)+.001)/60)%1440;}
wstring dateLabel(int d){return format(L"%04d 年 %d 月 %d 日",d/10000,d/100%100,d%100);}
wstring hm(int n){return format(L"%02d:%02d",n/60%24,n%60);}
int monthDays(int m){int n=31;while(n>28&&dateSerial(m*100+n)<0)--n;return n;}
struct Panel:Canvas {
 std::vector<Hit> hits;Skin s=day;
 int page=0,hot=0,held=0,focus=0,edit=0,month=0,calMode=0;
 float mx=-1,my=-1,menuX=0,menuY=0;
 double t=0,u=0,enter=-1,finish=-1,changed=-1,hover=-1,since=-1,last=0,stamp=-1;
 bool touched=false;
 std::vector<U> backdrop;
 int savedW=0,savedH=0;
 int cachedPage=0,cachedDate=0,cachedMinute=-1;
 double cachedTime=-1;
 std::map<int,std::pair<float,double>> knobs;
 int date=0,minute=0;
 sun::State pos{};sun::Day solar{0};std::array<float,241> track{};
 float twilight=0,dark=0;
 wstring info,typed;
 U fg=0,paper=0,detail=0;
 Options committed;Preferences prefs;int savedLight=0,savedWindow=180,savedHorizon=0;
 meteo::Settings prevWeather;
 void snapshot(){prevWeather=app.weather;committed=app.opt;prefs=app.pref;savedLight=app.lamps;savedWindow=app.bearing;savedHorizon=app.horizon;touched=false;}
 void cancel(){if(touched){app.weather=prevWeather;app.synchronize();app.opt=committed;app.pref=prefs;app.lamps=savedLight;app.bearing=savedWindow;app.horizon=savedHorizon;app.calendar(true);touched=false;}}
 void say(wstring msg){info=msg;since=now();app.dirty=true;}
 void persist(){
  if(app.save(app.opt)){snapshot();say(L"设置已保存");}
  else say(L"保存失败，请检查磁盘空间");
 }
 void go(int n){
  if(!page){snapshot();enter=now();}
  finish=-1;page=n;hot=focus=edit=held=calMode=0;changed=now();hits.clear();info.clear();
  month=(app.opt.target?app.opt.target:cnDate(app.instant(app.paused?app.stopTime:now())))/100;
  app.dirty=true;
 }
 void close(bool revert=false){
  if(!page)return;
  if(revert)cancel();else if(touched){persist();if(touched)return;}
  finish=now();app.dirty=true;held=focus=edit=hot=0;
 }
 void update(double utc,double time){
  t=time;u=utc;pos=sun::position(u);date=cnDate(u);minute=cnMinute(u);
  static double lat=0,lon=0;
  if(solar.begin!=sun::midnight(u)||lat!=sun::lat||lon!=sun::lon){
   lat=sun::lat;lon=sun::lon;
   solar=sun::Day(u);
   for(int i=0;i<=240;i++)track[i]=float(sun::position(solar.begin+i*360).alt);
  }
  twilight=ease((13-pos.alt)/10);dark=ease((2-pos.alt)/10);
  s=app.pref.theme==1?day:app.pref.theme==2?night:between(between(day,sunset,twilight),night,dark);
  float nightMix=app.pref.theme==2?1:app.pref.theme==1?0:dark;
  if(nightMix>.08f&&nightMix<.94f){
   // Keep text legible while the panel passes through middle luminance.
   bool low=nightMix>.56f;
   s.ink=low?0xffffff:0x1c1422;s.sub=low?0xfff7ff:0x301d2c;
   s.accent=low?0xffe7bc:0x542338;s.active=low?0xffdbac:0x762d38;
   s.frost=blend(s.frost,low?0x10203d:0xfff8e6,.28f);
   s.depth=.89;
  }
  if(app.pref.contrast){s.sub=s.ink;s.depth=.965;}
  if(!app.pref.glass)s.depth=.966;
  detail=blend(s.ink,s.frost,.80);
  paper=blend(s.frost,white,app.pref.theme==2?.095f:.67f-.575f*nightMix);
  fg=nightMix>.56?0x13223d:white;
 }
 int hit(float x,float y){
  for(auto it=hits.rbegin();it!=hits.rend();++it)
   if(x>=it->x&&x<it->x+it->w&&y>=it->y&&y<it->y+it->h)return it->id;
  return 0;
 }
 void region(int id,float x,float y,float w,float h,bool shade=true){
  hits.push_back({id,x,y+delta,w,h});
  if(id==hot&&shade)box(x,y,w,h,8,s.accent,(id==held?.18f:.09f)*(app.pref.motion?ease((t-hover)/.095):1));
  if(id==focus)box(x,y,w,h,7,s.accent,.9,1.7);
 }
 void rule(float x,float y,float w){box(x,y,w,1,0,s.ink,.15);}
 void chip(int id,float x,float y,float w,float h,wstring label,bool selected=false,int glyph=-1){
  box(x,y+1.5f,w,h,9,0x182448,selected?.11:.055);
  box(x,y,w,h,9,selected?s.active:paper,selected?1:.9);
  box(x,y,w,h,9,white,.27,.9);
  U c=selected?fg:s.ink;
  if(glyph>=0)icon(glyph,x+19,y+h/2,17,c);
  text(x+w/2+(glyph>=0?10:0),y+h/2+(held==id?1:0),label,15.5,c,.5);
  region(id,x,y,w,h);
 }
 void toggle(int id,float x,float y,bool on){
  box(x,y-13,46,26,13,on?s.active:blend(s.frost,s.sub,.35));
  float target=on?1:0;
  auto [it,newValue]=knobs.try_emplace(id,target,t);
  auto& v=it->second;
  if(v.first!=target){v={target,t};}
  float k=app.pref.motion?ease((t-v.second)/.152f):1;
  if(newValue){k=1;v.second=t-1;}
  k=on?k:1-k;
  dot(x+13+20*k,y,10,white);
  region(id,x-8,y-20,62,40);
 }
 void segment(int id,float x,float y,float w,std::vector<wstring> v,int idx,int start=-1){
  box(x,y,w,40,10,s.ink,.079);
  float a=(w-8)/v.size();
  for(int j=0;j<(int)v.size();j++){
   float X=x+4+j*a;
   if(j==idx){box(X,y+5,a,32,8,0x162433,.12);box(X,y+4,a,32,8,paper);}
   U c=j==idx?s.accent:s.sub;
   int k=j==idx?2:0;
   if(start>=0)icon(j?g_play:g_clock,X+17,y+20,15,c);
   text(X+a/2+(start>=0?11:0),y+20,v[j],15,c,.5,k);
   region(id+j,X,y+3,a,34);
  }
 }
 void brand(float x,float y,float size=45){
  sprite(4,x,y-size/2,size,size);
  text(x+size+12,y-8,L"六月之约",21,s.ink,0,2,1.6);
  text(x+size+13,y+14,L"JUNE PROMISE",10.3,s.sub,0,0,1.49);
 }
 void header(){
  glass(190,78,1060,654,23,s.frost,s.shine,s.depth);
  brand(221,120);
  rule(190,161,1060);
  const wchar_t* labels[]={L"倒计时",L"光影",L"环境",L"显示",L"常规",L"关于"};
  const int glyphs[]={g_calendar,g_sun,g_wind,g_display,g_sliders,g_info};
  float x=503;
  for(int j=0;j<6;j++){
   bool on=(page==10&&j==3)||(page==9&&j==2)||page==j+1||(j==1&&page==7);float width=(j==0?83:67);
   if(on)box(x,158,width,3.4,1.5,s.active);
   U c=on?s.accent:s.sub;
   icon(glyphs[j],x+12,120,20,c);text(x+31,120,labels[j],16,c,0,on?2:0);
   region(j+1,x-9,99,width+18,42);x+=width+30;
  }
  icon(g_close,1203,120,22,s.sub);region(Close,1182,99,42,42);
 }
 void foot(wstring tips){
  rule(234,651,972);
  text(234,690,tips,14.5,s.sub);
  text(1047,690,L"恢复默认",15,s.sub,.5);region(Reset,999,669,96,42);
  chip(Save,1100,669,106,42,L"保存设置",true);
 }
 void input(int id,float x,float y,float w,wstring value,int glyph=-1){
  box(x,y,w,42,8,paper,.82);
  box(x,y,w,42,8,edit==id?s.accent:s.ink,edit==id?.84f:.13f,1);
  if(glyph>=0)icon(glyph,x+22,y+21,18,s.sub);
  text(x+(glyph>=0?42:13),y+21,edit==id?typed+L"|":value,15.5,s.ink);
  if(id==Date||id==First||id==Clock)icon(g_down,x+w-19,y+21,16,s.sub);
  region(id,x,y,w,42);
 }
 float at(double d)const{return (d-solar.begin)/86400.;}
 wstring event(double stamp){return hm(int(at(stamp)*1440+.5));}
 float curve(float alt){
  float v=sinf(alt*sun::rad)+.014538f;
  return 258-(v<0?70.f*tanhf(v*2.27f):159.f*v);
 }
 void arch(float X,float Y){
  // Sky from the accepted B study. Crossfade in solar altitude, independent of UI theme.
  area(X-6,Y-6,402,494,[&](U&p,float a,float b){
   float x=a-6,y=b-6;
   float d=y<195?sqrtf(sq(x-195)+sq(y-195))-195:sdf(x,y,390,482,13);
   if(d>0){if(d>4)p=blend(p,s.ink,.16f*sat(6-d));else p=blend(p,white,.23f);return;}
   int i=clamp(int(x*2),0,779),j=clamp(int(y*2),0,963);
   auto pixel=[&](int k){return ((const U*)art[k].addr)[j*780+i];};
   U c=twilight==0?pixel(6):dark==1?pixel(8):blend(blend(pixel(6),pixel(7),twilight),pixel(8),dark);
   p=blend(p,c,sat(.5f-d*z));
  });
  const float base=Y+258;
  for(int i=0;i<390;i+=9)line(X+i,base,X+i+4,base,white,.62,1);
  float sunX=X+362*float(at(u))+14,sunY=Y+curve(pos.alt);
  float dist=0;
  for(int j=1;j<=240;j++){
   float x=X+14+(j-1)*(362.f/240),y=Y+curve(track[j-1]),b=Y+curve(track[j]);
   bool elapsed=x<sunX&&y<=base;
   if(elapsed||fmodf(dist,9)<4.8){
    line(x,y+1,x+362.f/240,b+1,0x243850,.45,2.5);
    line(x,y,x+362.f/240,b,elapsed?0xffe8a5:white,.97,elapsed?2.3f:1.65f);
   }
   dist+=sqrtf(2.275f+sq(y-b));
  }
  for(double e:{solar.rise,solar.set}){dot(X+14+362*at(e),base,5,white);dot(X+14+362*at(e),base,3.5,0xffdc93);}
  for(float y=sunY+16;y<Y+346;y+=5)line(sunX,y,sunX,y+1,white,.66,1);
  bool lit=pos.alt>=-.833;
  U light=lit?0xffdb61:0x9de7ff;
  float size=lit?10:7;
  for(int i=9;i>0;--i)dot(sunX,sunY,size+2*i,light,.073);
  dot(sunX,sunY,size+5,white,.85,1);
  dot(sunX,sunY,size+1,white);dot(sunX,sunY,size-2,light);
  icon(g_pin,X+46,Y+345,18,white);text(X+62,Y+345,L"上海",16,white,0,0,3);
  text(X+34,Y+394,hm(minute),65,white,0,1,-1);
  wstring label=dateLabel(date);
  if(date%10000==621&&date/10000==2027)label+=L"　夏至";
  text(X+38,Y+445,label,16,white,0,0,.5);


 }
 void timePage(){
  arch(244,205);
  text(692,224,L"时间与光影",28,s.ink,0,2,1);
  segment(Live,994,204,210,{L"上海实时",L"时间试映"},app.previewDate!=0,1);
  input(Date,692,273,219,dateLabel(date),g_calendar);
  icon(g_home,1093,294,17,s.accent);text(1110,294,L"恢复实时",15,s.accent);
  box(1180,283,22,22,5,s.accent,.7,1);text(1191,294,L"R",13,s.accent,.5);
  region(Back,1076,273,130,42);
  rule(692,339,512);icon(g_clock,703,376,19,s.sub);
  text(722,376,app.previewDate?(app.fixedHour<0?L"昼夜巡游":L"试映时刻"):L"上海时间",16,s.ink);
  text(1172,375,edit==Clock?typed+L"|":hm(minute),30,s.ink,1,1);
  icon(g_down,1194,375,16,s.sub);region(Clock,1060,354,144,42);
  float x=708,y=420,w=480;
  float r=at(solar.rise),e=at(solar.set);
  float stop[]={0,at(solar.dawn),r,r+.05f,.44,.56,e-.05f,e,at(solar.dusk),1};
  U shades[]={0x293e78,0x8a8cc8,0xffba9d,0xffebb4,0x87d1f8,0x82cef4,0xffcf96,0xffac8d,0x9878aa,0x314675};
  area(x,y,w,8,[&](U&p,float a,float b){float f=a/w;int i=1;while(i<9&&f>stop[i])i++;
   p=blend(p,blend(shades[i-1],shades[i],(f-stop[i-1])/(stop[i]-stop[i-1])),sat(.5f-sdf(a,b,w,8,4)*z));});
  for(float v:{r,e})box(x+w*v-1,y-3,2,14,1,white,.96f);
  knob(x+w*at(u),y+4,Timeline);
  region(Timeline,x-11,y-13,w+22,35,false);
  for(int i=0;i<=4;i++)text(x+i*w/4,449,format(L"%02d:00",i*6),13.5,s.sub,.5);
  rule(692,478,512);
  int len=int(solar.length()/60+.5);
  wstring k[]={L"日出",L"日落",L"白昼"};
  int glyph[]={g_rise,g_set,g_sun};
  for(int i=0;i<3;i++){
   float a=699+i*191;icon(glyph[i],a+9,510,19,s.accent);text(a+24,510,k[i],15,s.sub);
   if(i<2)text(a,545,event(i?solar.set:solar.rise),27,s.ink,0,1);
   else {text(a,545,to_wstring(len/60),27,s.ink,0,1);text(a+34,545,L"时",16,s.ink);text(a+57,545,format(L"%02d",len%60),27,s.ink,0,1);text(a+91,545,L"分",16,s.ink);}
  }
  icon(g_height,703,589,19,s.sub);text(720,589,L"太阳高度",15,s.sub);text(797,589,format(L"%.1f°",pos.alt),19,s.ink,0,1);
  icon(g_compass,1055,589,19,s.sub);text(1074,589,L"方位角",15,s.sub);text(1133,589,format(L"%.1f°",pos.az),19,s.ink,0,1);
  region(More,690,491,516,119);rule(692,625,512);
  text(692,669,L"快速试映",16,s.ink);
  const wchar_t* names[]={L"元旦",L"春季",L"夏至"};int dates[]={20270101,20270321,20270621};
  for(int i=0;i<3;i++)chip(Preset+i,928+96*i,649,83,40,names[i],app.previewDate==dates[i]);
 }
 void knob(float x,float y,int id){
  float r=held==id?12:hot==id?10.5:9.5;
  dot(x,y+1,r+2,0x1b2c41,.14);dot(x,y,r,white);dot(x,y,r-3,s.active);
 }

 void calendar(float x,float y,bool floating){
  box(x,y,338,250,15,paper,.90);box(x,y,338,250,15,white,.26,1);
  int yy=month/100,mm=month%100,n=monthDays(month);
  text(x+169,y+22,format(L"%d 年 %d 月",yy,mm),16,s.ink,.5,2);
  for(int i=0;i<4;i++){
   int dx[]={55,283,20,318};
   float a=x+dx[i];
   icon(i%2?g_next:g_prev,a,y+22,16,s.sub);if(i>=2)icon(i%2?g_next:g_prev,a+(i%2?5:-5),y+22,16,s.sub);
   region(Prev+i,a-15,y+5,30,34);
  }
  for(int i=0;i<7;i++)text(x+37+44*i,y+57,wstring(1,L"日一二三四五六"[i]),14,s.sub,.5);
  int first=(serial(yy,mm,1)+4)%7;
  float height=first+n>35?28:33.5f;
  for(int i=1;i<=n;i++){
   int k=i+first-1;float a=x+37+44*(k%7),b=y+74+height*(k/7+.5f);
   bool sel=(floating?date:app.opt.target)==month*100+i;
   if(sel)box(a-18,b-13,36,26,8,s.active);
   text(a,b,to_wstring(i),15.5,sel?fg:s.ink,.5);
   region(Cal+i,a-20,b-height/2,40,height);
  }
 }
 void board(){
  text(234,207,L"中考倒计时",28,s.ink,0,2,1);
  text(1147,207,L"显示倒计时",16,s.sub,1);toggle(Show,1160,207,app.opt.visible);
  rule(234,240,972);
  text(234,270,L"中考首日",17,s.ink,0,2);
  if(app.opt.target){text(569,270,L"清除日期",14,s.accent,1);region(Clear,487,253,86,33);}
  input(First,234,296,338,app.opt.target?dateLabel(app.opt.target):L"选择或输入考试日期",g_calendar);
  calendar(234,349,false);
  text(234,623,L"开考时间",15,s.sub);
  input(Exam,330,603,160,app.pref.examTime<0?L"未设置":hm(app.pref.examTime),g_clock);
  text(569,623,L"可选",14,s.sub,1);
  text(631,270,L"板书预览",17,s.ink,0,2);
  text(1205,270,!app.opt.target?L"日期未设置":L"按上海实际日期计算",14,s.accent,1);
  photo(631,296,575,171,1.58,.57,.37);
  int value[]={app.opt.scale,app.opt.dx,app.opt.dy};
  const wchar_t* name[]={L"字号",L"水平位置",L"垂直位置"};
  for(int i=0;i<3;i++){
   float y=497+54*i;
   text(631,y,name[i],15.5,s.ink);
   float k=i==0?(value[i]-84)/19.f:.5f+value[i]/(i==1?44.f:12.f);
   box(717,y-3,390,6,3,s.ink,.15);box(717,y-3,390*k,6,3,s.active);
   knob(717+390*k,y,Scale+i);region(Scale+i,705,y-18,414,36,false);
   box(1129,y-17,77,34,9,paper,.81);
   text(1167,y,format(i?L"%d":L"%d %%",value[i]),15.5,s.ink,.5);
  }
  wstring hint=L"按上海自然日计数，试映不改变天数";
  if(!app.opt.target)hint=L"请按官方公布的日期填写";
  else if(app.pref.examTime>=0){
   auto seconds=86400LL*dateSerial(app.opt.target)+app.pref.examTime*60-28800-std::time(nullptr);
   hint=seconds<0?L"已到开考时刻，板书按上海自然日计数":
    format(L"距开考 %d 天 %02d 时 %02d 分　·　板书按上海自然日计数",int(seconds/86400),int(seconds/3600%24),int(seconds/60%60));
  }
  foot(hint);
 }
#include "weather_panel.inc"
 void environment(){
  chip(200,666,185,189,41,L"天气与风    W",true);
  text(234,207,L"教室环境",28,s.ink,0,2,1);text(1205,207,(app.previewDate?L"试映　":L"上海实时　")+hm(minute),15,s.sub,1);
  rule(234,240,972);
  const float cx=403,cy=426;
  dot(cx,cy,141,paper,.5);dot(cx,cy,141,white,.52,1.3);
  auto pt=[&](float a,float r){return std::pair<float,float>{cx+r*sinf(a*sun::rad),cy-r*cosf(a*sun::rad)};};
  for(int i=0;i<72;i++){
   auto a=pt(i*5,130),b=pt(i*5,i%6?125:118);
   line(a.first,a.second,b.first,b.second,s.sub,.74,i%6?1:1.7);
   if(i%18==0){auto c=pt(i*5,104);text(c.first,c.second,wstring(1,L"北东南西"[i/18]),17,s.ink,.5);}
  }
  U bearing=blend(0x9b4243,0x71cfff,dark);
  if(app.pref.theme==1)bearing=0x176575;
  for(int i=-38;i<=38;i++){
   auto b=pt(app.bearing+i,83);
   line(cx,cy,b.first,b.second,bearing,.041,2);
  }
  auto ray=[&](double angle,U c,bool dash){
   auto b=pt(angle,83);
   if(!dash)line(cx,cy,b.first,b.second,c,1,2.6);
   else for(int j=34;j<80;j+=7){auto a=pt(angle,j),d=pt(angle,j+4);line(a.first,a.second,d.first,d.second,c,1,1.7);}
   dot(b.first,b.second,9,white);dot(b.first,b.second,7.2,c);
  };
  ray(pos.az,0xf4a033,true);ray(app.bearing,bearing,false);
  dot(cx,cy,37,paper);text(cx,cy,format(L"%d°",app.bearing),20,s.ink,.5);
  region(Compass,cx-142,cy-142,284,284,false);
  dot(309,599,5,0xffb537);text(322,599,format(L"太阳 %.1f°",pos.az),15,s.sub);
  dot(443,599,5,bearing);text(456,599,L"左窗",15,s.sub);
  photo(630,256,576,214);
  text(630,499,L"窗向",16,s.ink);input(Bearing,683,478,83,format(L"%d°",app.bearing));
  text(782,499,L"地平遮挡",15,s.sub);
  input(Horizon,862,478,80,format(L"%d°",app.horizon));
  text(953,499,app.horizon?L"建筑估算":L"无遮挡估算",14,s.sub);
  rule(630,527,576);text(630,556,L"教室顶灯",16,s.ink);
  segment(Lamp,1016,536,190,{L"自动",L"开",L"关"},app.lamps);
  rule(630,584,576);text(630,613,L"播放环境动画",16,s.ink);toggle(Animation,1159,613,!app.paused);
  foot(L"正北 0°，顺时针增加　·　地平遮挡 0 至 89°");
 }
 void performance(){
  auto& p=app.perf;auto& d=app.desk;
  auto size=[](int n){return n==2?3840:n==1?2560:1920;};
  text(234,207,L"性能与画质",28,s.ink,0,2,1);
  text(1206,207,L"场景采样   /   F9",16,s.sub,1);
  rule(234,240,972);
  photo(234,268,387,218);
  text(234,522,format(L"%.1f FPS     %.1f ms",p.fps,p.ms),29,s.ink,0,2);
  text(234,563,format(L"目标 %d FPS     工作 %.1f ms",p.goal,p.work),16,s.sub);
  text(234,602,format(L"CPU %.0f%% 单核    内存 %.0f MiB",p.usage,p.ram),16,s.sub);
  auto line=[&](int i,const wchar_t* title,wstring value){
   float y=278+i*49;
   text(675,y,title,16,s.sub);text(1205,y,value,16,s.ink,1);
   if(i<5)rule(675,y+24,530);
  };
  line(0,L"画质",format(L"%ls   /   推荐 %dP",p.automatic?L"自动":L"手动锁定",size(p.g.level())*9/16));
  int w=app.finish.width;
  line(1,L"上次合成",format(L"%d × %d   /   %ls",w,w*9/16,p.light?L"低动效":L"高品质"));
  line(2,L"窗口输出",format(L"%d × %d    %d%%   %ls",app.w,app.h,p.density*100/96,p.refresh?format(L"%d Hz",p.refresh).c_str():L"刷新率未知"));
  line(3,L"图形",app.display.rc?(app.display.softwareGL?L"OpenGL 软件":L"OpenGL 分层   /   GPU 占用未知"):L"GDI 软件   /   GPU 占用未知");
  line(4,L"环境",format(L"%ls %d × %d   /   Windows %d",p.primary?L"主屏":L"副屏",p.screenW,p.screenH,p.build));
  const wchar_t* state=p.low?L"D42 内存不足，已限制画质":p.glLost?L"D41 图形故障，已切换 GDI":
    app.paused?L"手动暂停":d.onBattery?L"电池节能":d.quiet?L"低动效节能":
    !app.display.rc&&d.backend!=2?(app.display.softwareGL?L"软件设备，自动使用 GDI":L"D41 图形不可用，已使用 GDI"):
    !p.automatic?L"手动画质优先":p.g.step?L"持续负载，已调整":p.g.calibrated?L"自动监测中":L"关闭面板后继续采样";
  line(5,L"状态",state);
  chip(242,675,554,155,41,L"重新检测",false);
  chip(243,846,554,155,41,L"导出诊断",false);
  chip(240,1017,554,188,41,L"画质与帧率   D",true);
  text(675,623,L"4K 分层素材按档加载，手动超采样会增加负担",14,s.sub);
  rule(234,651,972);
  text(234,690,L"读数取自打开前的场景，面板期间暂停自动判断",15,s.sub);
  chip(244,930,669,130,42,L"恢复默认",false);
  chip(245,1076,669,130,42,L"返回显示",true);
 }
 void secondary(){
  const wchar_t* title[]={L"显示与性能",L"常规设置",L"关于六月之约",L"天文数据"};
  text(234,207,title[page-4],28,s.ink,0,2,1);rule(234,240,972);
  photo(234,273,386,217);
  text(235,526,page==4?(app.display.rc?(app.display.softwareGL?L"OpenGL · 软件设备":L"OpenGL · 分层合成"):L"GDI　·　软件兼容路径"):L"琉璃窗语　·　风铃",20,s.ink,0,2);
  text(235,567,page==4?format(L"窗口 %d × %d　　缩放 %u%%",app.w,app.h,app.dpi()*100/96):L"上海　·　东八区　　离线计算",16,s.sub);
  if(page==4)chip(241,468,593,153,41,L"画质   F9",false);
  if(page==4)chip(Sample,234,593,221,41,app.stats.active?L"采样中…":L"采样性能 30 秒　 F8",false,g_display);
  else text(235,610,L"试映只影响教室光影与挂钟",15,s.sub);
  const wchar_t *d[]={L"动画帧率",L"全屏显示",L"精细玻璃",L"界面动效",L"启动时全屏"};
  const wchar_t *g[]={L"界面主题",L"增强文字对比",L"板书换日淡入",L"界面动效",L"启动时全屏"};
  int keys[]={Full,Frost,Motion,StartFull},other[]={Contrast,Fade,Motion,StartFull};
  int v[]={app.full,app.pref.glass,app.pref.motion,app.pref.startFull},vv[]={app.pref.contrast,app.pref.fade,app.pref.motion,app.pref.startFull};
  for(int i=0;i<5;i++){
   float y=291+76*i;
   text(680,y,page==4?d[i]:g[i],17,s.ink);
   if(!i){
    if(page==4)segment(Rate,950,y-20,255,{L"15",L"24",L"30"},app.pref.rate==30?2:app.pref.rate==24?1:0);
    else segment(Theme,950,y-20,255,{L"自动",L"浅色",L"深色"},app.pref.theme);
   }else toggle(page==4?keys[i-1]:other[i-1],1159,y,(page==4?v:vv)[i-1]);
   if(i!=4)rule(680,y+38,525);
  }
  foot(page==4?L"D 桌面与画质选项　·　F9 查看性能":L"自动主题跟随上海太阳高度，试映时跟随试映时刻");
 }
 void details(){
  arch(244,205);
  if(page==6){
   sprite(4,698,221,76,76);
   text(795,245,L"六月之约",30,s.ink,0,2,2);
   text(797,281,L"JUNE PROMISE",13,s.sub,0,0,2);
   text(698,340,L"琉璃窗语　 /　风铃　　v0.6.5-preview",18,s.accent);
   rule(698,377,500);
   const wchar_t* lines[]={L"S　中考倒计时　　　  T　时间与光影",L"F7　天文数据　　　　R　恢复实时",L"1 / 2 / 3　元旦、春季、夏至巡游",L"空格　暂停动画　　　F11　全屏",L"Esc　取消修改并返回　　右键　菜单"};
   for(int i=0;i<5;i++)text(699,418+42*i,lines[i],16.5,s.ink);
   rule(698,620,500);
   text(699,663,L"上海天文时钟　·　离线运行　·　中考日期由用户填写",15,s.sub);
  }else{
   text(692,224,L"天文数据",28,s.ink,0,2,1);
   chip(2,1065,203,138,42,L"时间与光影",false,g_sun);
   text(693,282,dateLabel(date)+L"　"+hm(minute)+(app.previewDate?L"　试映":L"　上海实时"),17,s.accent);
   const wchar_t* labels[]={L"日出 / 日落",L"中天 / 昼长",L"民用晨昏",L"航海晨昏",L"天文晨昏",L"高度 / 方位"};
   double a[]={solar.rise,solar.transit,solar.dawn,solar.nauticalAM,solar.astroAM},b[]={solar.set,0,solar.dusk,solar.nauticalPM,solar.astroPM};
   for(int i=0;i<6;i++){
    float y=345+i*48;rule(692,y-24,511);text(693,y,labels[i],16,s.sub);
    text(1004,y,i==5?format(L"%.1f°",pos.alt):event(a[i]),22,s.ink,1,1);
    text(1196,y,i==5?format(L"%.1f°",pos.az):i==1?hm(int(solar.length()/60+.5)):event(b[i]),22,s.ink,1,1);
   }
   chip(RunDay,692,640,186,43,L"巡游当天光影",true,g_play);chip(Back,1029,640,172,43,L"恢复上海实时",false,g_home);
  }
 }
 void menu(){
  float x=menuX,y=menuY;
  glass(x,y,316,464,22,s.frost,s.shine,min(.95f,s.depth+.055f));
  brand(x+24,y+41,42);rule(x+17,y+80,282);
  int glyphs[]={g_calendar,g_sun,g_compass,g_home,app.paused?g_play:g_pause,g_expand,g_sliders,g_exit};
  const wchar_t* l[]={L"中考倒计时",L"时间与光影",L"天文数据",L"恢复上海实时",app.paused?L"继续动画":L"暂停动画",L"切换全屏",L"常规设置",L"退出"};
  const wchar_t* k[]={L"S",L"T",L"F7",L"R",L"空格",L"F11",L"",L"Alt + F4"};
  for(int i=0;i<8;i++){
   float v=y+107+42*i+(i>=4?12:0)+(i==7?12:0);
   bool active=hot==Menu+i||focus==Menu+i;
   if(i==4||i==7)rule(x+17,v-27,282);
   if(active)box(x+12,v-19,292,39,11,s.active);
   U c=active?fg:s.ink;icon(glyphs[i],x+37,v,19,c);
   text(x+62,v,l[i],16,c);text(x+286,v,k[i],14,active?c:s.sub,1);
   region(Menu+i,x+12,v-19,292,39,false);
  }
 }
 bool draw(double tm,double utc){
  if(!page)return false;
  if(finish>=0&&(!app.pref.motion||tm-finish>=.145)){
   page=0;app.display.releasePanel();release();std::vector<U>().swap(backdrop);cachedPage=0;
   app.dirty=true;return false;
  }
  auto v=fit(app.w,app.h);
  if(v.w<1||v.h<1)return false;
  start(app.picture,v.w,v.h,!app.pref.glass);
  update(utc,tm);
  float k=app.pref.motion?ease((t-enter)/.19f)* (finish<0?1:1-ease((t-finish)/.145)):1;
  delta=(1-k)*8;
  bool stable=k==1&&t-changed>.28&&t-hover>.18&&finish<0&&!held&&!edit&&!calMode&&!app.dirty;
  bool reusable=stable&&(page==2||page==6||page==7)&&t-since>2.25;
  // A fixed trial can keep its glass until the next user input. Live data
  // invalidates by clock, trial day and illumination changes instead.
  bool pinned=app.previewDate&&(app.fixedHour>=0||app.paused);
  bool cached=reusable&&cachedPage==page&&cachedMinute==minute&&cachedDate==date&&savedW==W&&savedH==H&&(pinned||t-cachedTime<1.45);
  if(!cached){hits.clear();blur();}
  if(page==8){pixels=background;menu();cachedPage=0;}
  else{
   int tint=24+int(19*dark);
   if(!cached){
    for(size_t i=0;i<pixels.size();i++)pixels[i]=Scaler::lerp(background[i],0x121a35,tint);
    header();
    if(app.pref.motion)delta+=5*(1-ease((t-changed)/.175));
    if(page==1)board();else if(page==2)timePage();else if(page==3)environment();else if(page==9)conditions();else if(page==10)performance();else if(page<=5)secondary();else details();
    if(calMode){
     hits.clear();glass(681,322,360,275,17,s.frost,s.shine,.986);
     calendar(692,334,true);
    }
    if(reusable){
     cachedPage=page;cachedMinute=minute;cachedDate=date;cachedTime=t;savedW=W;savedH=H;
     int l=int(194*z),r=int(342*z),top=int(160*z),bot=int(425*z);
     backdrop.resize((r-l)*(bot-top));
     for(int j=top;j<bot;j++)memcpy(backdrop.data()+(j-top)*(r-l),pixels.data()+j*W+l,4*(r-l));
    }else cachedPage=0;
   }else{
    // P2 bilinear sampling returns exact change rectangles. Skip the solid
    // interior. Re-shade live wallpaper in the glass shadow and outside it.
    size_t written=0;
    float inv=1/z;
    for(const auto q:dirtyTiles){
     if(q.x>=215*z&&q.x+q.w<=1225*z&&q.y>=79*z&&q.y+q.h<=731*z)continue;
     for(int j=q.y;j<q.y+q.h;j++){
      float y=(j+.5f)*inv;
      for(int i=q.x;i<q.x+q.w;i++){
       float x=(i+.5f)*inv;
       U p=Scaler::lerp(background[j*W+i],0x121a35,tint);
       if(x>142&&x<1298&&y>30&&y<780){
        float d=sdf(x-190,y-78,1060,654,23);
        if(d<=1)continue;
        if(d<47)p=blend(p,0x0e203f,.32f*sq(1-d/47)*(y<78?.45f:1.f));
       }
       pixels[j*W+i]=p;
      }
     }
     dirtyTiles[written++]=q;
    }
    dirtyTiles.resize(written);
    int l=int(194*z),r=int(342*z),top=int(160*z),bot=int(425*z);
    for(int j=top;j<bot;j++)memcpy(pixels.data()+j*W+l,backdrop.data()+(j-top)*(r-l),4*(r-l));
    dirtyTiles.push_back({l,top,r-l,bot-top});
   }
   if(page==2||page==6||page==7){
    float angle=app.pref.motion?(.026*sin(t*2.12)+.016*sin(t*3.37)+.05*exp(-3*(t-enter))*sin(7*(t-enter))):0;
    sprite(5,217,162,101,254.3,angle);
   }
  }
  if(!info.empty()&&t-since<2.15){
   float y=page==8?54:768;
   box(538,y-22,364,44,19,0x17283e,.93);text(720,y,info,16,white,.5);
  }
  if(k<1)for(size_t j=0;j<pixels.size();j++)pixels[j]=blend(background[j],pixels[j],k);
  if(cached&&!app.display.rc&&W==app.w&&H==app.h)
   app.display.refresh(pixels.data(),W,H,dirtyTiles);
  else app.display.composite(pixels.data(),W,H,app.w,app.h);
  return true;
 }
} ui;
} // namespace bell
bool overlay(double t,double utc){return bell::ui.draw(t,utc);}
bool panelActive(){return bell::ui.page!=0;}
void notifyUser(bool ok){
 if(!panelActive())bell::ui.go(4);
 bell::ui.say(ok?L"已写入配置目录的 metrics.csv":L"无法保存性能数据");
}
void teardownUI(){if(bell::ui.touched)app.save(app.opt);}
