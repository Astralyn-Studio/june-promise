#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commctrl.h>
#include <psapi.h>
#include <mmsystem.h>
#include <ctime>
#include <cmath>
#include <cstdio>
#include <memory>
#include "present.hpp"
#include "finish.hpp"
#include "sync.hpp"
using namespace june;
using std::wstring;
extern "C" const uint8_t artwork[], artwork_end[];
constexpr wchar_t title[]=L"六月之约";
constexpr wchar_t className[]=L"JunePromisePudong";
double now(){
 static double scale=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1./f.QuadPart;}();
 LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart*scale;
}
double cpu(){
 FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
 auto t=[](FILETIME f){return ((uint64_t(f.dwHighDateTime)<<32)+f.dwLowDateTime)*1e-7;};
 return t(k)+t(u);
}
#include "glass.hpp"
#include "desktop.hpp"
#include "performance.hpp"
void desktopMenu();
void updateDesktop(double);
bool overlay(double t,double utc);
bool panelActive();
void notifyUser(bool ok);
void teardownUI();
struct Preferences {
 int theme=0,motion=1,rate=30,glass=1,fade=1,contrast=0,examTime=-1,startFull=0;
};
bool compatibility=false,uncapped=false,snapshot=false,failGL=false,testInk=false;
int switchCount=0;
FILE* switchLog=nullptr;
struct Stats{
 double warm=0,first=0,startup=0;
 std::vector<meter::Sample> rows;
 bool active=false;double start=0,previous=0,c0=0,limit=0;
 size_t peak=0,priv=0;
 int dropped=0;
 std::vector<double> times,render;
 void begin(double seconds){*this=Stats{};limit=seconds;active=true;}
 void frame(double end,double duration,int missed){
  if(!active)return;
  if(!first){first=end;startup=meter::ms(meter::boot);}
  if(end-first<warm)return;
  if(start==0){start=end;c0=cpu();}
  else {if(meter::enabled){meter::row[13]=1000*(end-previous);rows.push_back(meter::row);}
   times.push_back(1000*(end-previous));render.push_back(1000*duration);dropped+=missed;}
  previous=end;
  if(times.size()%10==0){
   PROCESS_MEMORY_COUNTERS_EX p{};p.cb=sizeof(p);
   if(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p))){
    peak=std::max(peak,size_t(p.WorkingSetSize));priv=std::max(priv,size_t(p.PrivateUsage));
   }
  }
 }
 bool ready() const{return active&&start>0&&previous-start>=limit;}
 bool write(const wstring& file,const Presenter& display,int w,int h,int dpi,bool fs,int compositionWidth){
  active=false;if(times.empty())return false;
  FILE* f=_wfopen(file.c_str(),L"wb");if(!f)return false;
  double elapsed=previous-start,pct=100*(cpu()-c0)/elapsed;
  if(meter::enabled){
   if(auto trace=_wfopen(L"frames.csv",L"wb")){
    fputs("setup,geometry,ambient,projection,copy,glass,clock_config,scale,leaves,beads,cloth,present_chalk,worker_wait,interval\n",trace);
    for(auto& row:rows)for(int j=0;j<14;j++)fprintf(trace,"%.4f%c",row[j],j==13?'\n':',');
    fclose(trace);
   }
  }
  std::sort(times.begin(),times.end());std::sort(render.begin(),render.end());
  size_t i=(times.size()-1)*95/100;
  fprintf(f,"renderer,client_w,client_h,dpi,fullscreen,elapsed_s,intervals,present_fps,skipped_source_frames,interval_p95_ms,interval_max_ms,render_p95_ms,cpu_pct_of_one_core,peak_working_set_MiB,peak_private_MiB,composition_width,p50_ms,p99_ms,low1_fps,start_ms,handles,warm_s\r\n");
  DWORD handles=0;GetProcessHandleCount(GetCurrentProcess(),&handles);
  double p99=times[(times.size()-1)*99/100];
  fprintf(f,"\"%s\",%d,%d,%d,%d,%.3f,%zu,%.3f,%d,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%d,%.3f,%.3f,%.2f,%.2f,%lu,%.2f\r\n",display.driver.c_str(),w,h,dpi,int(fs),elapsed,times.size(),times.size()/elapsed,dropped,times[i],times.back(),render[i],pct,peak/1048576.,priv?priv/1048576.:-1.,compositionWidth,times[times.size()/2],p99,1000./p99,startup,handles,warm);
  return fclose(f)==0;
 }
};
struct App{
 Desktop desk;Performance perf;
 HINSTANCE inst{}; HWND win{}; Presenter display;
 std::unique_ptr<Film> film;
 light::Finish finish;int revision=0;
 Chalk ink,old;Bytes picture;
 int shown=-1,w=0,h=0;
 Options opt; Preferences pref;
 meteo::Settings weather;
 meteo::Station station;
 meteo::Point activePoint, localPoint;
 int localBearing=defaults::bearing,horizon=0,profileId=0;
 void loadLocalProfile(){
  wchar_t module[MAX_PATH]{};
  DWORD len=GetModuleFileNameW(nullptr,module,MAX_PATH);
  if(!len||len>=MAX_PATH)return;
  wstring path(module);
  path.resize(path.find_last_of(L"\\")+1);
  path+=L"location.local.ini";
  auto read=[&](const wchar_t* key){
   return int(GetPrivateProfileIntW(L"location",key,INT_MAX,path.c_str()));
  };
  int id=read(L"id"),angle=read(L"bearing");
  meteo::Point point{read(L"latitudeE5"),read(L"longitudeE5")};
  if(id<=0||id==INT_MAX||angle<0||angle>=360||
     point.lat < -8900000||point.lat>8900000||point.lon < -18000000||point.lon>18000000)return;
  localPoint=point;localBearing=angle;
  if(id==profileId)return;
  profileId=id;weather.place=point;bearing=angle;
  if(!save(opt))MessageBoxW(nullptr,L"本地设置保存失败",title,MB_ICONWARNING);
 }
 int trial=0;bool offline=false;
 void synchronize(bool refresh=false){
  sun::lat=weather.place.lat/1e5;sun::lon=weather.place.lon/1e5;
  if(scene&&!(activePoint==weather.place)){
    scene->last=-1e14;
    scene->field={};scene->needLamp=false;scene->level=-1;
    scene->pane.resetWeather(false);
  }
  activePoint=weather.place;
  auto config=weather;
  if(offline)config.live=0;
  station.set(config,refresh);
 }
 meteo::Input current(){
  return meteo::select(trial,previewDate,!offline&&weather.live,station.get().sample,time(nullptr));
 }
 wstring directory,config;
 WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT),0,0,{},{},{}};
 bool full=false,paused=false,dirty=true,autoTest=false,quit=false;
 double epoch=0,stopTime=0,transition=-5,lastCalendar=-2;
 long long tick=-1;
 Stats stats;
 std::unique_ptr<light::Atmosphere> scene;
 int bearing=defaults::bearing,lamps=0,previewDate=0;
 double previewStart=0,fixedHour=-1;
 double instant(double t)const{
  if(!previewDate)return double(std::time(nullptr));
  double h=fixedHour>=0?fixedHour:sun::cycle(4+(t-previewStart)*.2,24.);
  return double(dateSerial(previewDate))*86400.-sun::zoneSeconds+3600.*h;
 }
 void restoreLive(bool enable=true){
  trial=0;
  if(enable&&!offline)weather.live=1;
  switchScene(0);
  synchronize(!offline&&weather.live&&station.get().needsRefresh(time(nullptr)));
 }
 void switchScene(int date,double hour=-1){
  previewStart=paused?stopTime:now();previewDate=date;fixedHour=hour;
  dirty=true;caption();
 }

 UINT dpi()const{
  static auto fn=(UINT(WINAPI*)(HWND))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");
  return fn?fn(win):96;
 }
 void paths(){
  wchar_t buffer[MAX_PATH]={};
  if(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,nullptr,SHGFP_TYPE_CURRENT,buffer)!=S_OK)return;
  directory=wstring(buffer)+L"\\JunePromise";
  wstring previous=directory+L"\\settings.ini";
  auto p2=directory+L"-SolarP2\\settings.ini";
  if(GetFileAttributesW(p2.c_str())!=INVALID_FILE_ATTRIBUTES)previous=p2;
  auto oldConfig=directory+L"-Windbell\\settings.ini";
  if(GetFileAttributesW(oldConfig.c_str())!=INVALID_FILE_ATTRIBUTES)previous=oldConfig;
  directory+=L"-Pudong";
  CreateDirectoryW(directory.c_str(),nullptr);
  config=directory+L"\\settings.ini";
  wstring use=GetFileAttributesW(config.c_str())==INVALID_FILE_ATTRIBUTES?previous:config;
  profileId=int(GetPrivateProfileIntW(L"solar",L"profile",0,use.c_str()));
  horizon=std::clamp(int(GetPrivateProfileIntW(L"solar",L"horizon",0,use.c_str())),0,89);
  bearing=std::clamp(int(GetPrivateProfileIntW(L"solar",L"bearing",defaults::bearing,use.c_str())),0,359);
  lamps=std::clamp(int(GetPrivateProfileIntW(L"solar",L"lamps",0,use.c_str())),0,2);
  auto get=[&](const wchar_t* key,int def){return int(GetPrivateProfileIntW(L"board",key,def,use.c_str()));};
  opt.target=get(L"date",0);if(dateSerial(opt.target)<0)opt.target=0;
  opt.scale=std::clamp(get(L"scale",92),84,103);opt.dx=std::clamp(get(L"x",0),-22,22);
  opt.dy=std::clamp(get(L"y",0),-6,6);opt.visible=get(L"visible",1)!=0;
  auto ui=[&](const wchar_t*k,int d,int lo=0,int hi=1){return std::clamp(int(GetPrivateProfileIntW(L"wind",k,d,use.c_str())),lo,hi);};
  pref={ui(L"theme",0,0,2),ui(L"motion",1),ui(L"rate",30,15,30),ui(L"glass",1),ui(L"fade",1),ui(L"contrast",0),ui(L"examTime",-1,-1,1439),ui(L"startFull",0)};
  weather={{ui(L"lat",defaults::latitude,-8900000,8900000),ui(L"lon",defaults::longitude,-18000000,18000000)},ui(L"weather",1),ui(L"drops",1),ui(L"flash",0),ui(L"power",100,0,200),ui(L"open",1)};
  if(pref.rate!=15&&pref.rate!=24)pref.rate=30;
  loadLocalProfile();
  synchronize();
  if(!directory.empty()&&!offline)station.start(directory,weather);
 }
 bool save(Options o){
  if(config.empty())return false;
  auto tmp=config+L".tmp";FILE* f=_wfopen(tmp.c_str(),L"wb");if(!f)return false;
  int n=fprintf(f,"[board]\r\ndate=%d\r\nscale=%d\r\nx=%d\r\ny=%d\r\nvisible=%d\r\n",o.target,o.scale,o.dx,o.dy,o.visible);
  int env=fprintf(f,"[solar]\r\nbearing=%d\r\nlamps=%d\r\nhorizon=%d\r\nprofile=%d\r\n",bearing,lamps,horizon,profileId);
  int extra=fprintf(f,"[wind]\r\ntheme=%d\r\nmotion=%d\r\nrate=%d\r\nglass=%d\r\nfade=%d\r\ncontrast=%d\r\nexamTime=%d\r\nstartFull=%d\r\n",pref.theme,pref.motion,pref.rate,pref.glass,pref.fade,pref.contrast,pref.examTime,pref.startFull);
  int climate=fprintf(f,"lat=%d\r\nlon=%d\r\nweather=%d\r\ndrops=%d\r\nflash=%d\r\npower=%d\r\nopen=%d\r\n",weather.place.lat,weather.place.lon,weather.live,weather.drops,weather.flash,weather.power,weather.open);
  if(fclose(f)||climate<=0||n<=0||env<=0||extra<=0)return false;
  CopyFileW(config.c_str(),(config+L".bak").c_str(),FALSE);
  return MoveFileExW(tmp.c_str(),config.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING);
 }
 void caption(){
  wstring s=title;
  s+=previewDate?L"   ·   昼夜试映   ":L"   ·   上海实时   ";
  s+=L"T 光照    W 天气    F7 天文";
  if(!opt.visible)s+=L"   ·   净板";
  else if(!opt.target)s+=L"   ·   按 S 设置考试日期";
  else s+=L"   ·   上海时间   "+std::to_wstring(shown)+L" 天";
  s+=L"      F11 全屏    D 桌面";
  if(paused)s+=L"   |   暂停";
  if(stats.active)s+=L"   |   性能采样中";
  SetWindowTextW(win,s.c_str());
 }
 Options boardOptions()const{
  auto board=opt;
  if(!board.target)board.visible=0;
  return board;
 }
 void calendar(bool force=false){
  int n=days(opt.target,std::time(nullptr));if(n<0)n=0;
  if(n!=shown||force){
   revision++;old=std::move(ink);ink.build(*film,n,boardOptions());transition=shown<0||!pref.fade||!pref.motion||force?-5:now();shown=n;dirty=true;caption();
  }
 }
 void bounds(){
  MONITORINFO mi{};mi.cbSize=sizeof(mi);
  GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
  auto r=mi.rcMonitor;
  SetWindowPos(win,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
 }
 void fullscreen(){
  if(!full){
   GetWindowPlacement(win,&placement);
   full=true;SetWindowLongPtrW(win,GWL_STYLE,WS_POPUP|WS_VISIBLE);bounds();
  }else{
   full=false;SetWindowLongPtrW(win,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
   SetWindowPlacement(win,&placement);
   SetWindowPos(win,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);
  }
  dirty=true;
 }
 void pause(bool p){
  if(paused==p)return;
  if(p)stopTime=now();else {double elapsed=now()-stopTime;epoch+=elapsed;previewStart+=elapsed;}
  paused=p;caption();dirty=true;
 }
 void exportPerformance(){
  auto& p=perf;
  if(!directory.empty())if(auto f=_wfopen((directory+L"\\last-performance.txt").c_str(),L"wb")){
   auto& target=desk.child?desk.canvas:display;
   fprintf(f,"WinBuild=%d display=%dx%d refresh=%d primary=%d dpi=%d output=%dx%d composite=%d backend=%s softwareGL=%d maxTexture=%d\n",
    p.build,p.screenW,p.screenH,p.refresh,int(p.primary),p.density,p.outputW,p.outputH,finish.width,
    target.rc?"GL":"GDI",int(target.softwareGL),p.maxTexture);
   fprintf(f,"auto=%d step=%d changes=%d light=%d lowMemory=%d glLost=%d suspended=%d covered=%d paused=%d battery=%d night=%d\n",
    p.automatic,p.g.step,p.g.changes,p.light,p.low,p.glLost,desk.suspended(),desk.covered,paused,desk.onBattery,p.night);
   fprintf(f,"target=%d fps=%.2f interval_ms=%.2f work_ms=%.2f cpu_one_core=%.1f working_MiB=%.1f\n",p.goal,p.fps,p.ms,p.work,p.usage,p.ram);
   fclose(f);
  }
  desk.exportLog();
 }
 void render(double t){
  double begin=now();meter::begin();
  long long step=(long long)(std::max(0.,(paused?stopTime:t)-epoch)*film->hz);
  int skipped=tick<0?0:int(std::max(0LL,step-tick-1));tick=step;
  double utc=instant(paused?stopTime:t);
  scene->force=(desk.quiet?.002f:.01f)*weather.power;scene->open=weather.open;scene->flash=weather.flash&&desk.effects&&!desk.quiet;
  scene->water=weather.drops&&desk.effects;
  scene->pane.particles=desk.effects;

  float dt=paused?0.f:float(std::clamp(t-lastDraw,0.,.10));
  scene->horizon=horizon;
  auto& target=desk.child?desk.canvas:display;
  if(switchCount>0){
   desk.backend=switchCount%2?1:2;
   desk.quality=1+switchCount%3;
   dirty=true;
  }
  bool desktopFrame=desk.child!=nullptr;
  int backend=desktopFrame?desk.backendForSurface():desk.backend;
  if(target.preference!=backend){perf.nextCheck=0;perf.glLost=false;}
  target.select(backend);
  if(desktopFrame&&!target.dc){
   desk.log("dc-lost",40);desk.detach();desk.forceGdi=true;desk.next=0;return;
  }
  bool hadGL=desktopFrame&&target.rc;
  bool panel=panelActive()&&!desk.child;
  bool testing=autoTest||snapshot||switchCount;
  int dw=w,dh=h;
  if(desktopFrame){
   RECT client{};
   if(GetClientRect(desk.child,&client)&&client.right>0&&client.bottom>0){
    dw=client.right;dh=client.bottom;
   }else{dw=desk.area.right-desk.area.left;dh=desk.area.bottom-desk.area.top;}
  }
  target.current();
  bool eco=desk.quiet||desk.onBattery;
  int oldLevel=perf.actual;
  perf.detect(target.window,target,dw,dh,desk.cap*100+pref.rate,desktopFrame,t,directory,testing);
  perf.choose(target,desk.quality,compatibility,eco,testing,desk.cap!=0);
  scene->pane.economy=perf.light;
  scene->backend(target.rc&&!panel);
  const auto weatherFrame=current();
  if(snapshot){
   FILE* raw=_wfopen(L"snapshot.bgra",L"wb");
   if(!raw){exitCode=6;quit=true;return;}
   fclose(raw);
   for(int n=0;n<60;n++)scene->frame(*film,picture,utc,bearing,lamps,weatherFrame.sample,.1f,22,weatherFrame.channel);
   dt=1.f/30;
  }
  auto sky=scene->frame(*film,picture,utc,bearing,lamps,weatherFrame.sample,dt,22,
                        weatherFrame.channel,paused?4.f:float(std::max(0.,t-lastDraw)));
  auto& weatherNow=weatherFrame.sample;
  perf.night=perf.active&&!desk.cap&&desktopFrame&&sky.deep>.85f&&weatherNow.rain<=0&&weatherNow.snow<=0&&weatherNow.wind<3&&weatherNow.storm<=0;
  perf.goal=perf.rate(desk.cap,pref.rate,eco);
  float opacity=std::min(1.f,.79f+.21f*sky.light+.11f*sky.lamp);
  float a=std::clamp(float((t-transition)/.8),0.f,1.f);
  a=a*a*(3-2*a);
  if(panel){
   scene->invalidate();
   light::Finish::beads(*scene,sky,picture,picture,light::W,light::H);
   light::Finish::cloth(*film,scene->pane,picture,light::W,light::H,scene->pair);
   if(a<1)old.draw(picture,(1-a)*opacity);
   ink.draw(picture,a*opacity);
   if(!overlay(t,utc))display.present(picture,w,h,true);
   finish.refresh=true;
  }else{
   double configStart=now();
   try{finish.configure(*film,perf.actual);}
   catch(const std::bad_alloc&){
    if(!perf.actual)throw;
    perf.low=true;perf.actual=0;desk.log("memory",42);
    finish.configure(*film,0);
   }
   double configTime=now()-configStart;
   bool redraw=dirty||desk.dirty||finish.refresh;
   auto options=boardOptions();if(testInk)options.visible=1;
   auto compose=[&](bool gpu){
    finish.compose(*film,*scene,sky,picture,testInk?50:shown,options,revision,a,opacity,gpu);
   };
   compose(scene->gpu);
   Bytes readback;
   if(scene->gpu){
    auto v=fit(dw,dh);
    if(desk.child&&desk.fill){
     int wide=std::max(dw,(dh*16+8)/9),high=std::max(dh,(dw*9+15)/16);
     v={(dw-wide)/2,(dh-high)/2,wide,high};
    }
    bool ok=!failGL&&target.layers.draw(*film,*scene,finish,picture,utc,v,a,opacity);
    if(ok&&snapshot){
     readback.resize(size_t(dw)*dh*4);glReadBuffer(GL_BACK);
     glReadPixels(0,0,dw,dh,GL_BGRA,GL_UNSIGNED_BYTE,readback.data());
     ok=glGetError()==GL_NO_ERROR;
    }
    if(!ok||!SwapBuffers(target.dc)){
     perf.glLost=true;target.dropGL();scene->backend(false);
     sky=scene->frame(*film,picture,utc,bearing,lamps,weatherFrame.sample,0,22,weatherFrame.channel);
     finish.refresh=true;redraw=true;compose(false);
    }
   }
   if(!target.rc){
    auto data=(const uint32_t*)finish.canvas.data();
    if(!redraw&&finish.width==dw&&finish.height==dh)target.refresh(data,dw,dh,finish.updates);
    else target.composite(data,finish.width,finish.height,dw,dh,desk.child&&desk.fill);
   }
   if(switchCount>0){
    DWORD handles=0;GetProcessHandleCount(GetCurrentProcess(),&handles);
    PROCESS_MEMORY_COUNTERS m{};GetProcessMemoryInfo(GetCurrentProcess(),&m,sizeof(m));
    if(switchLog)fprintf(switchLog,"%d,%d,%d,%d,%.3f,%.3f,%lu,%llu\n",switchCount,desk.backend,int(target.rc!=nullptr),finish.width,configTime*1000,(now()-begin)*1000,handles,(unsigned long long)m.WorkingSetSize);
    if(!--switchCount)quit=true;
   }
   if(snapshot){
    if(auto raw=_wfopen(L"snapshot.bgra",L"wb")){
     if(target.rc)for(int y=dh-1;y>=0;y--)fwrite(readback.data()+size_t(y)*dw*4,4,dw,raw);
     else fwrite(finish.canvas.data(),1,finish.canvas.size(),raw);
     fclose(raw);
    }
    if(auto info=_wfopen(L"snapshot.txt",L"wb")){
     fprintf(info,"%s | adapter=%s | %dx%d | %d\n",target.driver.c_str(),target.adapter.c_str(),dw,dh,finish.width);fclose(info);
    }
    quit=true;
   }
   if(hadGL&&!target.rc){desk.log("gl-lost",41);desk.forceGdi=true;}
   desk.dirty=false;
  }
  meter::mark(11);dirty=false;lastDraw=t;
  double end=now();
  int priorStep=perf.g.step;
  perf.sample(end,end-begin,!paused&&!panel&&oldLevel==perf.actual&&!switchCount,
              perf.goal,!desk.cap&&pref.rate==30,meter::enabled&&autoTest);
  if(perf.g.step!=priorStep)desk.log(perf.g.step>priorStep?"adapt-down":"adapt-up");
  stats.frame(end,end-begin,skipped);
  if(stats.ready()){
   wstring report=autoTest?L"metrics.csv":directory+L"\\metrics.csv";
   bool ok=stats.write(report,display,w,h,dpi(),full,finish.width);
   if(autoTest){quit=true;exitCode=ok?0:4;return;}
   caption();
   notifyUser(ok);
  }
 }
 int exitCode=0; double lastDraw=-1;
 void run(){
  epoch=now();if(paused)stopTime=epoch;
  bool hidden=false;
  while(!quit){
   MSG msg;
   while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
    if(msg.message==WM_QUIT){quit=true;break;}
    TranslateMessage(&msg);DispatchMessageW(&msg);
   }
   if(quit)break;
   double t=now();
   if(t-lastCalendar>=1){
    lastCalendar=t;calendar();
    if(paused&&!previewDate)dirty=true;
   }
   updateDesktop(t);
   bool visible=!desk.suspended()&&(desk.wanted?(desk.child&&!desk.covered):(!IsIconic(win)&&w&&h));
   if(visible&&desk.child&&desk.dirty)dirty=true;
   if(visible&&hidden){
    dirty=true;lastDraw=t;scene->last=-1e14;scene->invalidate();finish.refresh=true;
    if(!paused){epoch=t;tick=-1;}
   }
   if(visible==hidden){
    perf.interrupt();
    desk.log(visible?"resume":desk.screenOff?"display-off":desk.locked?"locked":desk.sleeping?"sleep":desk.covered?"covered":"hidden");
   }
   hidden=!visible;
   int rate=perf.rate(desk.cap,pref.rate,desk.quiet||desk.onBattery);
   double next=rate==30&&!paused?epoch+double(tick+1)/film->hz:lastDraw+1./rate;
   bool motion=panelActive();
   if(motion&&paused)next=lastDraw+1./pref.rate;
   if(desk.quiet||desk.onBattery)next=std::max(next,lastDraw+1./15);
   if(uncapped&&autoTest)next=t;
   bool blend=t-transition<.84;
   if(visible&&(dirty||((!paused||motion)&&t>=next)||(paused&&blend))){
    render(t);if(paused&&blend)MsgWaitForMultipleObjects(0,nullptr,FALSE,32,QS_ALLINPUT);
   }else{
    DWORD delay=(!visible||(paused&&!motion))?350:DWORD(std::clamp(std::ceil((next-t)*1000),1.,40.));
    MsgWaitForMultipleObjects(0,nullptr,FALSE,delay,QS_ALLINPUT);
   }
  }
 }
} app;
#include "wind.hpp"
#include "input.hpp"
#include "desktop_menu.inc"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM a,LPARAM b){
 auto& d=app.desk;
 if(m==d.taskbar&&m){
  d.tray=false;d.trayDue=0;d.trayMiss=0;d.next=0;
  if(d.wanted){
   d.log("taskbar-created");
   if(!d.sameShell()){d.detach();d.restart();}
  }
  return 0;
 }
 switch(m){
 case Desktop::callback:
  if(b==WM_RBUTTONUP||b==WM_CONTEXTMENU)desktopMenu();
  if(b==WM_LBUTTONDBLCLK)preview(true);
  return 0;
 case Desktop::restore:d.log("second-launch");preview();return 0;
 case WM_SYSCOMMAND:
  if((a&0xfff0)==SC_RESTORE&&d.wanted&&d.controllerMinimized){preview();return 0;}
  break;
 case WM_WTSSESSION_CHANGE:
  if(a==WTS_SESSION_LOCK||a==WTS_SESSION_UNLOCK)d.locked=a==WTS_SESSION_LOCK;
  if(a==WTS_CONSOLE_DISCONNECT||a==WTS_REMOTE_DISCONNECT)d.disconnected=true;
  if(a==WTS_CONSOLE_CONNECT||a==WTS_REMOTE_CONNECT)d.disconnected=false;
  if(!d.suspended()){app.synchronize(true);app.lastCalendar=-2;}
  d.next=0;app.dirty=true;return 0;
 case WM_MOVE:app.perf.nextCheck=0;break;
 case WM_SIZE:app.display.rebind=true;app.w=LOWORD(b);app.h=HIWORD(b);app.dirty=true;return 0;
 case WM_DPICHANGED:{
  if(d.wanted){d.detach();d.restart();}
  auto r=(RECT*)b;
  if(app.full)app.bounds();else SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
  app.dirty=true;return 0;}
 case WM_SETTINGCHANGE:if(a!=SPI_SETWORKAREA)break;[[fallthrough]];
 case WM_DISPLAYCHANGE:app.perf.key=0;d.detach();d.restart();if(app.full)app.bounds();app.dirty=true;return 0;
 case WM_POWERBROADCAST:
  if(a==PBT_POWERSETTINGCHANGE&&b){
   auto p=reinterpret_cast<POWERBROADCAST_SETTING*>(b);
   if(IsEqualGUID(p->PowerSetting,Desktop::monitorPower)&&p->DataLength==sizeof(DWORD)){DWORD state;memcpy(&state,p->Data,sizeof(state));d.screenOff=state==0;}
   app.dirty=true;return TRUE;
  }
  if(a==PBT_APMSUSPEND){d.sleeping=true;return TRUE;}
  if(a!=PBT_APMRESUMEAUTOMATIC&&a!=PBT_APMRESUMESUSPEND)return TRUE;
  d.sleeping=false;d.screenOff=false;d.next=0;
  [[fallthrough]];
 case WM_TIMECHANGE:app.synchronize(true);app.lastCalendar=-2;app.dirty=true;return TRUE;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(h,&ps);EndPaint(h,&ps);app.dirty=true;return 0;}
 case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
 case WM_MOUSEWHEEL:case WM_CONTEXTMENU:case WM_CAPTURECHANGED:case WM_KILLFOCUS:
 case WM_KEYDOWN:case WM_CHAR:
  if(uiMessage(h,m,a,b))return 0;
  break;
 case WM_SETCURSOR:if(LOWORD(b)==HTCLIENT&&bell::ui.page&&bell::ui.hot){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}break;
 case WM_CLOSE:app.quit=true;return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,a,b);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
 app.inst=instance;
 auto res=FindResourceW(instance,MAKEINTRESOURCEW(301),RT_RCDATA);
 DWORD count=0;HANDLE localFont=AddFontMemResourceEx(LockResource(LoadResource(instance,res)),SizeofResource(instance,res),nullptr,&count);
 auto aware=(BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext");
 if(aware)aware(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_STANDARD_CLASSES};InitCommonControlsEx(&cc);
 int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 int backend=-1;bool desktopGdi=false;bool eco=false;bool fullscreen=false,asWallpaper=false;int width=0,height=0,seconds=0;
 for(int i=1;i<argc;i++){
  wstring s=argv[i];if(s==L"--fullscreen")fullscreen=true;
  if(s.rfind(L"--preview=",0)==0){
   int d=_wtoi(s.c_str()+10);if(d<30000000&&dateSerial(d)>=0)app.previewDate=d;
  }
  if(s.rfind(L"--hour=",0)==0)app.fixedHour=std::clamp(_wtof(s.c_str()+7),0.,23.999);
  if(s==L"--desktop-gdi")desktopGdi=true;
  if(s==L"--wallpaper")asWallpaper=true;
  if(s==L"--offline")app.offline=true;
  if(s.rfind(L"--weather=",0)==0)app.trial=std::clamp(_wtoi(s.c_str()+10),0,9);
  if(s==L"--test-low-memory")app.perf.simulateLow=true;
  if(s==L"--trace")meter::enabled=true;
  if(s==L"--uncapped")uncapped=true;
  if(s==L"--gdi")backend=2;
  if(s==L"--gl")backend=1;
  if(s==L"--eco")eco=true;
  if(s==L"--compat")compatibility=true;
  if(s==L"--test-init"){backend=1;app.display.simulateInitFailure=true;}
  if(s==L"--test-fallback"){backend=1;failGL=true;}
  if(s==L"--snapshot")snapshot=true;
  if(s==L"--test-ink")testInk=true;
  if(s.rfind(L"--switches=",0)==0)switchCount=std::clamp(_wtoi(s.c_str()+11),0,100);
  if(s.rfind(L"--bench=",0)==0)seconds=std::clamp(_wtoi(s.c_str()+8),3,3600);
  if(s.rfind(L"--size=",0)==0)swscanf(s.c_str()+7,L"%dx%d",&width,&height);
 }
 LocalFree(argv);
 HANDLE instanceLock=CreateMutexW(nullptr,FALSE,L"Local\\JunePromise-Pudong");
 if(!instanceLock)return 2;
 if(GetLastError()==ERROR_ALREADY_EXISTS){
  // The mutex is created before the artwork is decoded. A second launch
  // during a cold start must not lose the request to restore the controller.
  if(!asWallpaper){
   for(int i=0;i<100;i++){
    HWND prev=FindWindowW(className,nullptr);
    if(prev&&PostMessageW(prev,Desktop::restore,0,0))break;
    Sleep(50);
   }
  }
  CloseHandle(instanceLock);return 2;
 }
 try{
  app.paths();app.film=std::make_unique<Film>(artwork,size_t(artwork_end-artwork));
  WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.style=CS_OWNDC|CS_DBLCLKS;wc.lpfnWndProc=proc;wc.hInstance=instance;
  wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=className;
  if(!RegisterClassExW(&wc))throw std::runtime_error("Register");
  RECT area{};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
  int aw=area.right-area.left,ah=area.bottom-area.top;
  if(width<320||height<180||width>7680||height>4320){auto v=fit(aw*83/100,ah*82/100);width=v.w;height=v.h;}
  RECT r{0,0,width,height};AdjustWindowRectEx(&r,WS_OVERLAPPEDWINDOW,FALSE,0);
  int ww=r.right-r.left,wh=r.bottom-r.top;
  app.win=CreateWindowExW(0,className,title,WS_OVERLAPPEDWINDOW,area.left+std::max(0,(aw-ww)/2),area.top+std::max(0,(ah-wh)/2),ww,wh,nullptr,nullptr,instance,nullptr);
  if(!app.win)throw std::runtime_error("Window");
  RECT c{};GetClientRect(app.win,&c);
  SetWindowPos(app.win,nullptr,0,0,ww+width-c.right,wh+height-c.bottom,SWP_NOMOVE|SWP_NOZORDER);
  app.desk.init(app.win,app.directory);
  if(backend>=0)app.desk.backend=backend;
  if(desktopGdi)app.desk.compatibility=true;
  if(eco)app.desk.quiet=true;
  if(switchCount)switchLog=_wfopen(L"switches.csv",L"wb");
  // WGL may retain the windowed back buffer until its first swap. Bind
  // only after the final client size is established on fullscreen startup.
  if((fullscreen||app.pref.startFull)&&(!asWallpaper||seconds)){
   ShowWindow(app.win,SW_SHOW);app.fullscreen();
  }
  app.display.setup(app.win,app.film->width,app.film->height,app.desk.backend);
  if(seconds&&meter::enabled)if(auto f=fopen("resource-trend.csv","w")){
   fputs("elapsed,fps,interval_ms,work_ms,cpu_one_core,rss_MiB,handles,level,target\n",f);fclose(f);
  }
  if(seconds){app.autoTest=true;app.stats.begin(seconds);if(meter::enabled)app.stats.warm=1.5;}
  app.scene=std::make_unique<light::Atmosphere>(*app.film);app.previewStart=now();
  app.calendar();
  if(asWallpaper&&!seconds)wallpaper();
  else{
   if(!snapshot)app.render(now());
   if(!app.full)ShowWindow(app.win,SW_SHOW);
  }
  timeBeginPeriod(1);app.run();timeEndPeriod(1);
 }catch(const std::exception&){
  MessageBoxW(nullptr,L"启动或帧解码失败，请核验原始发行包。",title,MB_ICONERROR);app.exitCode=3;
 }
 if(switchLog)fclose(switchLog);
 app.desk.close();teardownUI();app.display.close();if(app.win)DestroyWindow(app.win);
 if(localFont)RemoveFontMemResourceEx(localFont);
 if(instanceLock)CloseHandle(instanceLock);
 return app.exitCode;
}
