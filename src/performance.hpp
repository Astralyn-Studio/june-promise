#pragma once
#include "adaptive.hpp"
// The cache contains a non-identifying environment checksum, step and date.
// No monitor serial, path, adapter string, user or location is persisted.
struct Performance {
 Governor g;
 int outputW=0,outputH=0,refresh=0,density=96,build=0,screenW=0,screenH=0;
 int actual=-1,goal=30,saved=-1,maxTexture=0;
 unsigned key=0;
 bool primary=false,low=false,simulateLow=false,skip=false,glLost=false;
 bool night=false,light=false,automatic=false,active=false;
 double nextCheck=0,start=0,baseCPU=0,last=0,cost=0,fps=0,ms=0,work=0,usage=0,ram=0;
 int count=0;
 wstring cache;
 void interrupt(){last=start=cost=0;count=0;g.interrupt();}
 void retest(){
  key=0;skip=true;low=false;glLost=false;interrupt();
  if(!cache.empty())DeleteFileW(cache.c_str());
 }
 void detect(HWND window,Presenter& p,int w,int h,int preferred,bool desktop,double t,const wstring& dir,bool testing){
  if(nextCheck>t&&outputW==w&&outputH==h&&key)return;
  outputW=w;outputH=h;nextCheck=t+2;
  MONITORINFOEXW info{};info.cbSize=sizeof(info);
  GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info);
  primary=(info.dwFlags&MONITORINFOF_PRIMARY)!=0;
  auto rect=info.rcMonitor;
  screenW=rect.right-rect.left;screenH=rect.bottom-rect.top;
  DEVMODEW mode{};mode.dmSize=sizeof(mode);
  refresh=EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode)&&mode.dmDisplayFrequency>1?int(mode.dmDisplayFrequency):0;
  auto dpi=(UINT(WINAPI*)(HWND))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");
  density=dpi?dpi(window):96;
  MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);GlobalMemoryStatusEx(&mem);
  if(!build){
   OSVERSIONINFOW os{};os.dwOSVersionInfoSize=sizeof(os);
   auto version=(LONG(WINAPI*)(OSVERSIONINFOW*))(void*)GetProcAddress(GetModuleHandleW(L"ntdll"),"RtlGetVersion");
   if(version&&!version(&os))build=os.dwBuildNumber;
  }
  maxTexture=p.maxTexture;
  unsigned id=2166136261u;
  auto mix=[&](unsigned v){id=(id^v)*16777619u;};
  for(auto v:{w,h,screenW,screenH,refresh,density,build,preferred,int(desktop),int(p.rc!=nullptr),maxTexture,int(mem.ullTotalPhys>>20)})mix(v);
  mix(rect.left);mix(rect.top);
  for(auto ch:info.szDevice)mix(ch);
  for(auto ch:p.adapter)mix((unsigned char)ch);
  if(key==id)return;
  key=id;interrupt();
  cache=testing||dir.empty()?L"":dir+L"\\performance-55.txt";
  saved=-1;
  if(!skip&&!cache.empty())if(auto f=_wfopen(cache.c_str(),L"rb")){
   unsigned token;long long date;int n;auto stamp=time(nullptr);
   if(fscanf(f,"%u %lld %d",&token,&date,&n)==3&&token==key&&date>0&&date<=stamp&&stamp-date<604800&&n>=0&&n<=5)saved=n;
   fclose(f);
  }
  skip=false;
  int top=light::Finish::level(w,h,0);
  g.reset(top,saved);
  if(!g.calibrated)saved=-1;
 }
 int rate(int cap,int setting,bool eco)const{
  int n=cap==1?30:cap==2?20:cap==3?15:setting;
  if(eco||low)return 15;
  return active&&!cap?std::min(n,night?15:g.limit()):n;
 }
 void choose(Presenter& p,int quality,bool compat,bool eco,bool testing,bool fixed){
  automatic=!quality&&!compat;
  active=automatic&&!eco&&!testing&&!low;
  int next=quality?std::min(2,quality-1):g.level();
  if(compat||quality==4||eco)next=0;
  if(next>0&&next!=actual){
   MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);
   if(simulateLow||(GlobalMemoryStatusEx(&mem)&&std::min(mem.ullAvailPhys,mem.ullAvailPageFile)<(next==2?320ull:192ull)*1048576))low=true;
  }
  if(p.rc&&p.maxTexture<(next==2?3840:next==1?2560:1920)){glLost=true;p.dropGL();}
  actual=low?0:next;
  light=low||compat||eco||quality==4||(automatic&&g.step>0);
  if(fixed)night=false;
 }
 void sample(double t,double elapsed,bool valid,int rate,bool rates,bool trace){
  if(!valid||!last||t-last>.5||t<=last){
   interrupt();last=valid?t:0;start=t;baseCPU=cpu();return;
  }
  double dt=t-last;last=t;cost+=elapsed;++count;
  if(t-start>=1){
   double span=t-start;
   fps=count/span;ms=1000/fps;work=1000*cost/count;
   auto c=cpu();usage=100*(c-baseCPU)/span;baseCPU=c;
   PROCESS_MEMORY_COUNTERS m{};
   if(GetProcessMemoryInfo(GetCurrentProcess(),&m,sizeof(m)))ram=m.WorkingSetSize/1048576.;
   if(trace)if(auto f=fopen("resource-trend.csv","a")){
    DWORD handles=0;GetProcessHandleCount(GetCurrentProcess(),&handles);
    fprintf(f,"%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%lu,%d,%d\n",meter::ms(meter::boot)/1000,fps,ms,work,usage,ram,handles,actual,rate);
    fclose(f);
   }
   start=t;count=0;cost=0;
  }
  if(!active||night){g.interrupt();return;}
  g.sample(dt,elapsed,rate,rates);
  if(g.calibrated&&saved!=g.step&&!cache.empty()){
   saved=g.step;
   if(auto f=_wfopen(cache.c_str(),L"wb")){
    fprintf(f,"%u %lld %d\n",key,(long long)time(nullptr),saved);fclose(f);
   }
  }
 }
};
