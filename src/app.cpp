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
#include "lighting.hpp"
using namespace june;
using std::wstring;
extern "C" const uint8_t artwork[], artwork_end[];
constexpr wchar_t title[]=L"六月之约";
constexpr wchar_t className[]=L"JunePromiseP2";
double now(){
 static double scale=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1./f.QuadPart;}();
 LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart*scale;
}
double cpu(){
 FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
 auto t=[](FILETIME f){return ((uint64_t(f.dwHighDateTime)<<32)+f.dwLowDateTime)*1e-7;};
 return t(k)+t(u);
}
static INT_PTR CALLBACK noteProc(HWND d,UINT m,WPARAM w,LPARAM l){
 if(m==WM_INITDIALOG){SetDlgItemTextW(d,302,(const wchar_t*)l);return TRUE;}
 if(m==WM_COMMAND&&(LOWORD(w)==IDCANCEL||LOWORD(w)==IDOK)){EndDialog(d,0);return TRUE;}
 return FALSE;
}
void note(HWND h,const wchar_t* text){
 DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(102),h,noteProc,(LPARAM)text);
}
struct Stats{
 bool active=false;double start=0,previous=0,c0=0,limit=0;
 size_t peak=0,priv=0;
 int dropped=0;
 std::vector<double> times,render;
 void begin(double seconds){*this=Stats{};limit=seconds;active=true;}
 void frame(double end,double duration,int missed){
  if(!active)return;
  if(start==0){start=end;c0=cpu();}
  else {times.push_back(1000*(end-previous));render.push_back(1000*duration);dropped+=missed;}
  previous=end;
  if(times.size()%10==0){
   PROCESS_MEMORY_COUNTERS_EX p{};p.cb=sizeof(p);
   if(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p))){
    peak=std::max(peak,size_t(p.WorkingSetSize));priv=std::max(priv,size_t(p.PrivateUsage));
   }
  }
 }
 bool ready() const{return active&&start>0&&previous-start>=limit;}
 bool write(const wstring& file,const Presenter& display,int w,int h,int dpi,bool fs){
  active=false;if(times.empty())return false;
  FILE* f=_wfopen(file.c_str(),L"wb");if(!f)return false;
  double elapsed=previous-start,pct=100*(cpu()-c0)/elapsed;
  std::sort(times.begin(),times.end());std::sort(render.begin(),render.end());
  size_t i=(times.size()-1)*95/100;
  fprintf(f,"renderer,client_w,client_h,dpi,fullscreen,elapsed_s,intervals,present_fps,skipped_source_frames,interval_p95_ms,interval_max_ms,render_p95_ms,cpu_pct_of_one_core,peak_working_set_MiB,peak_private_MiB\r\n");
  fprintf(f,"\"%s\",%d,%d,%d,%d,%.3f,%zu,%.3f,%d,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\r\n",display.driver.c_str(),w,h,dpi,int(fs),elapsed,times.size(),times.size()/elapsed,dropped,times[i],times.back(),render[i],pct,peak/1048576.,priv?priv/1048576.:-1.);
  return fclose(f)==0;
 }
};
struct App{
 HINSTANCE inst{}; HWND win{}; Presenter display;
 std::unique_ptr<Film> film;
 Chalk ink,old;Bytes picture;
 int shown=-1,w=0,h=0;
 Options opt;
 wstring directory,config;
 WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT),0,0,{},{},{}};
 bool full=false,paused=false,dirty=true,autoTest=false,quit=false;
 double epoch=0,stopTime=0,transition=-5,lastCalendar=-2;
 long long tick=-1;
 Stats stats;
 std::unique_ptr<light::Stage> scene;
 int bearing=180,lamps=0,previewDate=0;
 double previewStart=0,fixedHour=-1;
 double instant(double t)const{
  if(!previewDate)return double(std::time(nullptr));
  double h=fixedHour>=0?fixedHour:sun::cycle(4+(t-previewStart)*.2,24.);
  return double(dateSerial(previewDate))*86400.-28800.+3600.*h;
 }
 void describe(){
  double u=instant(paused?stopTime:now());auto s=sun::position(u);sun::Day day(u);
  auto fmt=[&](double t){
   int n=int((t-day.begin)/60+.5);wchar_t buf[16];
   swprintf(buf,16,L"%02d:%02d",n/60,n%60);return wstring(buf);
  };
  time_t cn=time_t(u)+28800;tm local{};gmtime_s(&local,&cn);
  wchar_t b[512];
  swprintf(b,512,L"上海  %04d-%02d-%02d   %02d:%02d    %ls\n太阳高度 %.1f°     方位 %.1f°     窗向 %d°\n日出 %ls     中天 %ls     日落 %ls\n民用晨昏   %ls  /  %ls\n航海晨昏   %ls  /  %ls\n天文晨昏   %ls  /  %ls",
   local.tm_year+1900,local.tm_mon+1,local.tm_mday,local.tm_hour,local.tm_min,previewDate?L"试映":L"实时",s.alt,s.az,bearing,
   fmt(day.rise).c_str(),fmt(day.transit).c_str(),fmt(day.set).c_str(),fmt(day.dawn).c_str(),fmt(day.dusk).c_str(),fmt(day.nauticalAM).c_str(),fmt(day.nauticalPM).c_str(),fmt(day.astroAM).c_str(),fmt(day.astroPM).c_str());
  note(win,b);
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
  directory+=L"-SolarP2";
  CreateDirectoryW(directory.c_str(),nullptr);
  config=directory+L"\\settings.ini";
  wstring use=GetFileAttributesW(config.c_str())==INVALID_FILE_ATTRIBUTES?previous:config;
  bearing=std::clamp(int(GetPrivateProfileIntW(L"solar",L"bearing",180,config.c_str())),0,359);
  lamps=std::clamp(int(GetPrivateProfileIntW(L"solar",L"lamps",0,config.c_str())),0,2);
  auto get=[&](const wchar_t* key,int def){return int(GetPrivateProfileIntW(L"board",key,def,use.c_str()));};
  opt.target=get(L"date",0);if(dateSerial(opt.target)<0)opt.target=0;
  opt.scale=std::clamp(get(L"scale",100),84,103);opt.dx=std::clamp(get(L"x",0),-22,22);
  opt.dy=std::clamp(get(L"y",0),-6,6);opt.visible=get(L"visible",1)!=0;
 }
 bool save(Options o){
  if(config.empty())return false;
  auto tmp=config+L".tmp";FILE* f=_wfopen(tmp.c_str(),L"wb");if(!f)return false;
  int n=fprintf(f,"[board]\r\ndate=%d\r\nscale=%d\r\nx=%d\r\ny=%d\r\nvisible=%d\r\n",o.target,o.scale,o.dx,o.dy,o.visible);
  int env=fprintf(f,"[solar]\r\nbearing=%d\r\nlamps=%d\r\n",bearing,lamps);
  if(fclose(f)||n<=0||env<=0)return false;
  CopyFileW(config.c_str(),(config+L".bak").c_str(),FALSE);
  return MoveFileExW(tmp.c_str(),config.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING);
 }
 void caption(){
  wstring s=title;
  s+=previewDate?L"   ·   昼夜试映   ":L"   ·   上海实时   ";
  s+=L"T 光照    F7 天文";
  if(!opt.visible)s+=L"   ·   净板";
  else if(!opt.target)s+=L"   ·   演示 128 天，按 S 设置考试日期";
  else s+=L"   ·   上海时间   "+std::to_wstring(shown)+L" 天";
  s+=L"      F11 全屏    右键菜单";
  if(paused)s+=L"   |   暂停";
  if(stats.active)s+=L"   |   性能采样中";
  SetWindowTextW(win,s.c_str());
 }
 void calendar(bool force=false){
  int n=days(opt.target,std::time(nullptr));if(n<0)n=128;
  if(n!=shown||force){
   old=std::move(ink);ink.build(*film,n,opt);transition=shown<0?-5:now();shown=n;dirty=true;caption();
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
 void render(double t){
  double begin=now();
  long long step=(long long)(std::max(0.,(paused?stopTime:t)-epoch)*film->hz);
  int skipped=tick<0?0:int(std::max(0LL,step-tick-1));tick=step;
  auto sky=scene->render(*film,picture,instant(paused?stopTime:t),bearing,lamps,int(tick%film->frames));
  float opacity=.79f+.21f*sky.light+.11f*sky.lamp;
  float a=std::clamp(float((t-transition)/.8),0.f,1.f);
  a=a*a*(3-2*a);
  if(a<1)old.draw(picture,(1-a)*opacity);
  ink.draw(picture,a*opacity);
  display.present(picture,w,h,dirty);dirty=false;
  double end=now();stats.frame(end,end-begin,skipped);
  if(stats.ready()){
   wstring report=autoTest?L"metrics.csv":directory+L"\\metrics.csv";
   bool ok=stats.write(report,display,w,h,dpi(),full);
   if(autoTest){quit=true;exitCode=ok?0:4;return;}
   caption();
   note(win,ok?(L"采样已保存到\n"+report).c_str():L"无法保存报告。");
  }
 }
 int exitCode=0;
 void run(){
  epoch=now();if(paused)stopTime=epoch;
  while(!quit){
   MSG msg;
   while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
    if(msg.message==WM_QUIT){quit=true;break;}
    TranslateMessage(&msg);DispatchMessageW(&msg);
   }
   if(quit)break;
   double t=now();
   if(t-lastCalendar>=1){lastCalendar=t;calendar();}
   bool visible=!IsIconic(win)&&w&&h;
   double next=epoch+double(tick+1)/film->hz;
   bool blend=t-transition<.84;
   if(visible&&(dirty||(!paused&&t>=next)||(paused&&blend))){
    render(t);if(paused&&blend)MsgWaitForMultipleObjects(0,nullptr,FALSE,32,QS_ALLINPUT);
   }else{
    DWORD delay=(!visible||paused)?400:DWORD(std::clamp(std::ceil((next-t)*1000),1.,40.));
    MsgWaitForMultipleObjects(0,nullptr,FALSE,delay,QS_ALLINPUT);
   }
  }
 }
} app;
static INT_PTR CALLBACK settings(HWND d,UINT m,WPARAM a,LPARAM){
 auto fill=[&](Options o){
  wchar_t date[24]={};if(o.target)swprintf(date,24,L"%04d-%02d-%02d",o.target/10000,o.target/100%100,o.target%100);
  SetDlgItemTextW(d,201,date);SetDlgItemInt(d,202,o.scale,TRUE);SetDlgItemInt(d,203,o.dx,TRUE);SetDlgItemInt(d,204,o.dy,TRUE);
  CheckDlgButton(d,206,o.visible?BST_CHECKED:BST_UNCHECKED);
 };
 if(m==WM_INITDIALOG){fill(app.opt);return TRUE;}
 if(m==WM_COMMAND){
  int cmd=LOWORD(a);
  if(cmd==IDCANCEL){EndDialog(d,0);return TRUE;}
  if(cmd==205){fill({});return TRUE;}
  if(cmd==IDOK){
   Options o;wchar_t input[64];GetDlgItemTextW(d,201,input,64);
   int y=0,mo=0,day=0;
   if(input[0]){
    if(wcslen(input)!=10||!std::all_of(input,input+10,[](wchar_t x){return (x>=48&&x<=57)||x==45;})||std::count(input,input+10,L'-')!=2||input[4]!=L'-'||input[7]!=L'-'||swscanf(input,L"%4d-%2d-%2d",&y,&mo,&day)!=3||
     serial(y,mo,day)<0||wcsspn(input,L"0123456789-")!=10){
     note(d,L"请填写有效日期，例如 YYYY-MM-DD，或留空。");return TRUE;
    }
    o.target=y*10000+mo*100+day;
   }
   BOOL v1,v2,v3;o.scale=GetDlgItemInt(d,202,&v1,TRUE);o.dx=GetDlgItemInt(d,203,&v2,TRUE);o.dy=GetDlgItemInt(d,204,&v3,TRUE);
   if(!v1||!v2||!v3||o.scale<84||o.scale>103||o.dx< -22||o.dx>22||o.dy< -6||o.dy>6){
    note(d,L"请在标注范围内输入整数。");return TRUE;
   }
   o.visible=IsDlgButtonChecked(d,206)==BST_CHECKED;
   if(!app.save(o)){note(d,L"无法在本地用户目录保存设置。");return TRUE;}
   app.opt=o;app.calendar(true);EndDialog(d,1);return TRUE;
  }
 }
 return FALSE;
}
static INT_PTR CALLBACK skyDialog(HWND d,UINT m,WPARAM a,LPARAM){
 if(m==WM_INITDIALOG){
  SetDlgItemInt(d,501,app.bearing,FALSE);
  CheckRadioButton(d,502,504,502+app.lamps);
  int mode=!app.previewDate?0:(app.previewDate==20270101?1:(app.previewDate==20270321?2:3));
  CheckRadioButton(d,510,513,510+mode);
  return TRUE;
 }
 if(m==WM_COMMAND){
  if(LOWORD(a)==IDCANCEL){EndDialog(d,0);return TRUE;}
  if(LOWORD(a)==IDOK){
   BOOL valid;unsigned n=GetDlgItemInt(d,501,&valid,FALSE);
   if(!valid||n>=360){note(d,L"请填写 0 到 359 之间的窗户方位角。");return TRUE;}
   int old=app.bearing,oldLamp=app.lamps;app.bearing=n;
   for(int i=0;i<3;i++)if(IsDlgButtonChecked(d,502+i))app.lamps=i;
   if(!app.save(app.opt)){app.bearing=old;app.lamps=oldLamp;note(d,L"保存失败");return TRUE;}
   int dates[]={0,20270101,20270321,20270621};
   for(int i=0;i<4;i++)if(IsDlgButtonChecked(d,510+i))app.switchScene(dates[i]);
   EndDialog(d,1);return TRUE;
  }
 }
 return FALSE;
}
static void action(int k){
 switch(k){
 case VK_F11:app.fullscreen();break;
 case 'T':DialogBoxW(app.inst,MAKEINTRESOURCEW(104),app.win,skyDialog);break;
 case VK_F7:app.describe();break;
 case 'R':app.switchScene(0);break;
 case '1':app.switchScene(20270101);break;
 case '2':app.switchScene(20270321);break;
 case '3':app.switchScene(20270621);break;
 case VK_ESCAPE:if(app.full)app.fullscreen();break;
 case VK_SPACE:app.pause(!app.paused);break;
 case 'S':{
  bool prev=app.paused;app.pause(true);
  DialogBoxW(app.inst,MAKEINTRESOURCEW(101),app.win,settings);
  app.pause(prev);break;
 }
 case VK_F8:if(!app.stats.active){app.pause(false);app.stats.begin(30);app.caption();}break;
 case VK_F1:note(app.win,L"六月之约  /  P2   ·   离线教室展示\n\n双击或 F11    切换全屏\nEsc    返回窗口\n空格    暂停或继续\nS    板书    T    光照    F7    天文\nF8    性能    1 / 2 / 3    冬春夏    R    实时\nAlt + F4    退出\n\n未设日期时，128 天仅作演示。");break;
 case 'Q':PostMessageW(app.win,WM_CLOSE,0,0);break;
 }
}
static INT_PTR CALLBACK commands(HWND d,UINT m,WPARAM a,LPARAM){
 if(m==WM_INITDIALOG){
  if(app.full)SetDlgItemTextW(d,401,L"返回窗口      Esc");
  if(app.paused)SetDlgItemTextW(d,402,L"继续播放      空格");
  if(app.stats.active)EnableWindow(GetDlgItem(d,404),FALSE);
  return TRUE;
 }
 if(m==WM_COMMAND){
  int cmd=LOWORD(a);
  if(cmd==IDCANCEL){EndDialog(d,0);return TRUE;}
  int choices[]={VK_F11,VK_SPACE,'S',VK_F8,VK_F1,'Q','T',VK_F7};
  if(cmd>=401&&cmd<=408){EndDialog(d,choices[cmd-401]);return TRUE;}
 }
 return FALSE;
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_SIZE:app.w=LOWORD(b);app.h=HIWORD(b);app.dirty=true;return 0;
 case WM_DPICHANGED:{
  auto r=(RECT*)b;
  if(app.full)app.bounds();else SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
  app.dirty=true;return 0;}
 case WM_DISPLAYCHANGE:if(app.full)app.bounds();app.dirty=true;return 0;
 case WM_TIMECHANGE:case WM_POWERBROADCAST:app.lastCalendar=-2;app.dirty=true;return TRUE;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(h,&ps);EndPaint(h,&ps);app.dirty=true;return 0;}
 case WM_LBUTTONDBLCLK:action(VK_F11);return 0;
 case WM_KEYDOWN:if(!(b&(1LL<<30)))action(int(a));return 0;
 case WM_CONTEXTMENU:{
  auto cmd=DialogBoxW(app.inst,MAKEINTRESOURCEW(103),h,commands);
  if(cmd>0)action(int(cmd));
  return 0;}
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
 bool fullscreen=false,software=false;int width=0,height=0,seconds=0;
 for(int i=1;i<argc;i++){
  wstring s=argv[i];if(s==L"--fullscreen")fullscreen=true;
  if(s.rfind(L"--preview=",0)==0){
   int d=_wtoi(s.c_str()+10);if(dateSerial(d)>=0)app.previewDate=d;
  }
  if(s.rfind(L"--hour=",0)==0)app.fixedHour=std::clamp(_wtof(s.c_str()+7),0.,23.999);
  if(s==L"--gdi")software=true;
  if(s.rfind(L"--bench=",0)==0)seconds=std::clamp(_wtoi(s.c_str()+8),3,3600);
  if(s.rfind(L"--size=",0)==0)swscanf(s.c_str()+7,L"%dx%d",&width,&height);
 }
 LocalFree(argv);
 HANDLE instanceLock=CreateMutexW(nullptr,FALSE,L"Local\\JunePromise-P2");
 if(instanceLock&&GetLastError()==ERROR_ALREADY_EXISTS){
  auto prev=FindWindowW(className,nullptr);
  if(prev){if(IsIconic(prev))ShowWindow(prev,SW_RESTORE);SetForegroundWindow(prev);}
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
  app.display.setup(app.win,app.film->width,app.film->height,software);
  if(seconds){app.autoTest=true;app.stats.begin(seconds);}
  app.scene=std::make_unique<light::Stage>(*app.film);app.previewStart=now();
  app.calendar();ShowWindow(app.win,SW_SHOW);if(fullscreen)app.fullscreen();
  timeBeginPeriod(1);app.run();timeEndPeriod(1);
 }catch(const std::exception&){
  MessageBoxW(nullptr,L"启动或帧解码失败，请核验原始发行包。",title,MB_ICONERROR);app.exitCode=3;
 }
 app.display.close();if(app.win)DestroyWindow(app.win);
 if(localFont)RemoveFontMemResourceEx(localFont);
 if(instanceLock)CloseHandle(instanceLock);
 return app.exitCode;
}
