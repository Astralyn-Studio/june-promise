#pragma once
#include <wtsapi32.h>

// The preview stays top-level for broadcasts. Only a disposable child ever
// enters Explorer. Never reparent the controller or change SPI wallpaper.
struct Desktop {
 static constexpr UINT callback=WM_APP+52, restore=WM_APP+53;
 UINT taskbar=RegisterWindowMessageW(L"TaskbarCreated");
 HWND owner{},child{},parent{},icons{},back{};
 NOTIFYICONDATAW icon{};
 RECT area{};
 bool tray=false,wanted=false,locked=false,disconnected=false,sleeping=false;
 bool throttle=true,battery=true,quiet=false,effects=true,fill=false;
 bool covered=false,onBattery=false,dirty=false;
 int attempts=0,quality=0,backend=0,cap=0;
 inline static constexpr GUID monitorPower={0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};
 bool screenOff=false;
 HPOWERNOTIFY powerEvent=nullptr;
 double next=0;
 wstring directory,device;
 struct Screen {RECT rect;wstring name;};
 std::vector<Screen> screens;
 Presenter canvas;
 static DWORD pid(HWND h){
  DWORD p=0;
  if(h)GetWindowThreadProcessId(h,&p);
  return p;
 }
 static bool type(HWND h,const wchar_t* name){
  wchar_t s[80]{};
  return GetClassNameW(h,s,80)&&wcscmp(s,name)==0;
 }
 // Only accept icon views belonging to the current Shell. A popup WorkerW
 // may have an owner. GetParent would confuse that owner with a WS_CHILD parent.
 enum Layout {None,Classic,Raised,Legacy};
 Layout layout=None;
 HWND shell{},front{};
 DWORD shellPid=0;
 bool compatibility=false,forceGdi=false,controllerMinimized=false;
 int error=0,requestStep=0;
 DWORD nativeError=0;
 double trayDue=0;
 unsigned trayMiss=0;
 static bool root(HWND h){return h&&GetAncestor(h,GA_ROOT)==h;}
 static bool above(HWND first,HWND second){
  if(!first||!second||first==second)return false;
  HWND w=first;
  for(int n=0;n<4096&&(w=GetWindow(w,GW_HWNDNEXT));n++)
   if(w==second)return true;
  return false;
 }
 static bool closeRect(const RECT& a,const RECT& b){
  return std::abs(a.left-b.left)<=2&&std::abs(a.top-b.top)<=2&&
         std::abs(a.right-b.right)<=2&&std::abs(a.bottom-b.bottom)<=2;
 }
 static UINT dpiFor(HWND h){
  using Query=UINT(WINAPI*)(HWND);
  static auto fn=(Query)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");
  return fn&&h?fn(h):0;
 }
 static HWND view(HWND h){
  return h?FindWindowExW(h,nullptr,L"SHELLDLL_DefView",nullptr):nullptr;
 }
 static const wchar_t* reason(int code){
  switch(code){
   case 10:return L"未找到系统桌面，请等待资源管理器就绪";
   case 11:return L"未识别桌面图标层，请检查桌面是否已就绪";
   case 12:return L"未找到位于图标下方的安全背景层";
   case 13:return L"桌面布局请求无响应";
   case 14:return L"系统拒绝桌面操作，请联系设备管理员";
   case 20:return L"没有可用显示器";
   case 21:return L"背景层未覆盖所选屏幕，请尝试主屏";
   case 22:return L"无法转换屏幕坐标";
   case 23:return L"窗口尺寸与屏幕不符，请核对显示缩放";
   case 30:return L"无法注册壁纸窗口类";
   case 31:return L"无法创建桌面子窗口";
   case 32:return L"图标层顺序校验失败";
   case 33:return L"桌面宿主已切换";
   case 34:return L"壁纸窗口不可见";
   case 40:return L"桌面绘图上下文不可用";
   case 41:return L"OpenGL 不可用，已改用 GDI";
   case 50:return L"托盘暂不可用，可再次打开程序返回预览";
   default:return L"请查看桌面诊断";
  }
 }
 const char* mode()const{
  return layout==Classic?"classic":layout==Raised?"raised":layout==Legacy?"legacy":"none";
 }
 void log(const char* label,int code=0,DWORD win=0,HWND candidate=nullptr){
  if(directory.empty())return;
  auto path=directory+L"\\desktop-531.log";
  WIN32_FILE_ATTRIBUTE_DATA info{};
  bool rotate=GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info)&&info.nFileSizeLow>262144;
  if(auto f=_wfopen(path.c_str(),rotate?L"wb":L"ab")){
   HWND host=candidate?candidate:parent;
   RECT bounds{},actual{};
   if(host){GetClientRect(host,&bounds);MapWindowPoints(host,nullptr,(POINT*)&bounds,2);}
   if(child)GetWindowRect(child,&actual);
   fprintf(f,"%lld v0.6.3.2 %s D%02d win=%lu attempt=%d mode=%s shell=%p pid=%lu front=%p view=%p list=%d back=%p host=%p hostPid=%lu owner=%p child=%p actualParent=%p tray=%d dpi=%u/%u/%u area=%ld,%ld,%ld,%ld hostBounds=%ld,%ld,%ld,%ld actual=%ld,%ld,%ld,%ld render=%s\r\n",
    (long long)time(nullptr),label,code,win,attempts+1,mode(),shell,shellPid,front,icons,
    int(icons&&FindWindowExW(icons,nullptr,L"SysListView32",nullptr)),back,host,pid(host),
    host?GetWindow(host,GW_OWNER):nullptr,child,child?GetParent(child):nullptr,int(tray),
    dpiFor(owner),dpiFor(host),dpiFor(child),area.left,area.top,area.right,area.bottom,
    bounds.left,bounds.top,bounds.right,bounds.bottom,actual.left,actual.top,actual.right,actual.bottom,
    !canvas.dc?"none":canvas.rc?"GL":"GDI");
   fclose(f);
  }
 }
 bool fail(int code,DWORD win=0){
  error=win==ERROR_ACCESS_DENIED?14:code;nativeError=win;
  log("reject",code,win);
  return false;
 }
 bool sameShell()const{
  auto anchor=GetShellWindow();
  return shell&&shellPid&&pid(anchor)==shellPid&&pid(shell)==shellPid&&
         (anchor==shell||type(anchor,L"WorkerW"))&&type(shell,L"Progman")&&root(shell);
 }
 int verify(bool visible)const{
  if(!sameShell()||pid(parent)!=shellPid||pid(front)!=shellPid||pid(icons)!=shellPid||
     view(front)!=icons||!IsWindowVisible(parent)||!IsWindowVisible(front))return 33;
  if(child){
   if(GetParent(child)!=parent||pid(child)!=GetCurrentProcessId())return 33;
   RECT actual{};
   if(!GetWindowRect(child,&actual)||!closeRect(area,actual))return 23;
   if(visible&&!IsWindowVisible(child))return 34;
  }
  if(!root(front)||(front!=shell&&!type(front,L"WorkerW")))return 33;
  if(layout==Raised){
   if(parent!=front||!above(icons,back)||pid(back)!=shellPid||!type(back,L"WorkerW")||
      GetAncestor(back,GA_PARENT)!=front||view(back))return 32;
   if(child&&(!above(icons,child)||!above(child,back)))return 32;
  }else{
   if(!root(parent)||view(parent)||!above(front,parent))return 32;
   if(layout==Classic?!type(parent,L"WorkerW"):layout!=Legacy||parent!=shell)return 32;
  }
  return 0;
 }
 bool valid()const{return child&&verify(true)==0;}
 // Absolute coordinates may be negative. Never scale system rectangles a
 // second time. Accept at most two device pixels of DPI rounding per edge.
 bool localRect(RECT& local){
  local=area;
  SetLastError(0);
  if(!MapWindowPoints(nullptr,parent,(POINT*)&local,2)&&GetLastError())return fail(22,GetLastError());
  RECT bounds{},clipped{};
  if(!GetClientRect(parent,&bounds))return fail(22,GetLastError());
  if(!IntersectRect(&clipped,&local,&bounds)||!closeRect(local,clipped))return fail(21);
  local=clipped;
  return true;
 }
 static LRESULT CALLBACK surface(HWND h,UINT m,WPARAM a,LPARAM b){
  auto self=(Desktop*)GetWindowLongPtrW(h,GWLP_USERDATA);
  if(m==WM_NCCREATE){
   self=(Desktop*)((CREATESTRUCTW*)b)->lpCreateParams;
   SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)self);
  }
  if(m==WM_NCHITTEST)return HTTRANSPARENT;
  if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  if(m==WM_ERASEBKGND)return 1;
  if(m==WM_PAINT&&self)self->dirty=true;
  if(m==WM_NCDESTROY&&self&&self->child==h){
   self->canvas.close();
   self->child=nullptr;self->next=0;
  }
  return DefWindowProcW(h,m,a,b);
 }
 void monitors(){
  screens.clear();
  EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM ptr)->BOOL{
   auto& list=((Desktop*)ptr)->screens;
   MONITORINFOEXW s{};s.cbSize=sizeof(s);
   if(GetMonitorInfoW(m,&s)){
    Screen item{s.rcMonitor,s.szDevice};
    if(s.dwFlags&MONITORINFOF_PRIMARY)list.insert(list.begin(),item);
    else list.push_back(item);
   }
   return TRUE;
  },(LPARAM)this);
 }
 void detach(){
  canvas.close();
  if(child&&pid(child)==GetCurrentProcessId()&&child!=owner)DestroyWindow(child);
  child=nullptr;
 }
 int backendForSurface()const{
  return compatibility||forceGdi||layout==Raised?2:backend;
 }
 bool mount(HWND host,HWND background,Layout kind){
  parent=host;back=background;layout=kind;
  int issue=verify(false);
  if(issue)return fail(issue);
  RECT local{};
  if(!localRect(local))return false;
  // Keep the controller top-level. This new window is the only thing we
  // position, never any of the Explorer windows.
  DWORD ex=WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT;
  if(kind==Raised&&(GetWindowLongPtrW(host,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP))ex|=WS_EX_LAYERED;
  // WS_EX_LAYERED is incompatible with CS_OWNDC. This class uses a
  // common DC and GDI only. Ordinary worker windows retain CS_OWNDC.
  bool layered=(ex&WS_EX_LAYERED)!=0;
  if(layered&&!layerReady)return fail(30,layerError);
  SetLastError(0);
  child=CreateWindowExW(ex,layered?L"JunePromiseLayerCanvas":L"JunePromiseCanvas",L"",WS_CHILD|WS_DISABLED|WS_CLIPSIBLINGS,
   local.left,local.top,local.right-local.left,local.bottom-local.top,
   host,nullptr,GetModuleHandleW(nullptr),this);
  if(!child)return fail(31,GetLastError());
  auto reject=[&](int code,DWORD win=0){fail(code,win);detach();return false;};
  if((ex&WS_EX_LAYERED)&&!SetLayeredWindowAttributes(child,0,255,LWA_ALPHA))return reject(34,GetLastError());
  if(!SetWindowPos(child,kind==Raised?icons:HWND_BOTTOM,local.left,local.top,
    local.right-local.left,local.bottom-local.top,SWP_NOACTIVATE|SWP_NOOWNERZORDER))
   return reject(32,GetLastError());
  if((issue=verify(false)))return reject(issue);
  canvas.setup(child,1672,941,backendForSurface());
  if(!canvas.dc)return reject(40,GetLastError());
  if(!canvas.rc&&backendForSurface()!=2){
   log(canvas.softwareGL&&backend==0?"software-auto-gdi":"gl-unavailable",41);
  }
  ShowWindow(child,SW_SHOWNOACTIVATE);
  if(!child||(issue=verify(true)))return reject(issue?issue:33);
  error=0;nativeError=0;dirty=true;log("attached");
  return true;
 }
 bool discover(){
  shell=GetShellWindow();shellPid=pid(shell);front=icons=parent=back=nullptr;layout=None;
  if(shellPid&&type(shell,L"WorkerW")){
   // Some layouts report the icon WorkerW as the desktop. Only accept a
   // Progman in that same process. Never send requests to an arbitrary app.
   for(HWND w=FindWindowExW(nullptr,nullptr,L"Progman",nullptr);w;
       w=FindWindowExW(nullptr,w,L"Progman",nullptr))
    if(pid(w)==shellPid){shell=w;break;}
  }
  if(!sameShell())return fail(10);
  std::vector<HWND> roots;
  EnumWindows([](HWND w,LPARAM p)->BOOL{
   if(type(w,L"WorkerW")||type(w,L"Progman"))
    ((std::vector<HWND>*)p)->push_back(w);
   return TRUE;
  },(LPARAM)&roots);
  error=0;nativeError=0;
  // Only consider a verified Shell icon tree; its list control is optional
  // during Explorer startup and on desktops with hidden icons.
  for(auto w:roots){
   if(pid(w)!=shellPid||!root(w)||!IsWindowVisible(w)||(w!=shell&&!type(w,L"WorkerW")))continue;
   auto v=view(w);
   if(!v||pid(v)!=shellPid)continue;
   front=w;icons=v;
   log("icon-host");
   for(HWND b=FindWindowExW(w,nullptr,L"WorkerW",nullptr);b;
       b=FindWindowExW(w,b,L"WorkerW",nullptr)){
    if(pid(b)!=shellPid||!above(v,b)||view(b))continue;
    if(mount(w,b,Raised))return true;
    if(error==14)return false;
   }
   // Do not stop on a hidden, owned or wrong-monitor WorkerW. Recheck
   // membership and z-order after creation because the Shell may reparent.
   for(auto b:roots){
    if(b==w||!type(b,L"WorkerW")||pid(b)!=shellPid)continue;
    if(!IsWindowVisible(b)||view(b)||!above(w,b)){
     log("skip-sibling",12,0,b);continue;
    }
    if(mount(b,b,Classic))return true;
    if(error==14)return false;
   }
   // Older split desktops can leave Progman itself behind an icon WorkerW.
   // Never attach directly on top of a Progman-hosted DefView.
   if(requestStep>=3&&w!=shell&&!view(shell)&&IsWindowVisible(shell)&&above(w,shell)){
    if(mount(shell,shell,Legacy))return true;
    if(error==14)return false;
   }
  }
  if(!error)return fail(icons?12:11);
  return false;
 }
 bool classReady=false,layerReady=false;
 DWORD classError=0,layerError=0;
 void restart(){
  attempts=0;requestStep=0;forceGdi=false;
  error=0;nativeError=0;next=0;
 }
 bool attach(){
  detach();
  if(!classReady)return fail(30,classError);
  monitors();
  if(screens.empty())return fail(20);
  area=screens[0].rect;
  for(auto& s:screens)if(device==s.name)area=s.rect;
  if(discover())return true;
  if(!sameShell()||requestStep>=3||error==14||error>=30)return false;
  // Undocumented shell messages only request a split. A response is never
  // taken as proof of success. One bounded request per poll, then re-scan.
  const int step=requestStep++;
  DWORD_PTR reply=0;
  SetLastError(0);
  auto result=SendMessageTimeoutW(shell,0x052c,step?0xd:0,step==2?1:0,
    SMTO_ABORTIFHUNG|SMTO_BLOCK|SMTO_ERRORONEXIT,250,&reply);
  DWORD status=result?0:GetLastError();
  log(step==0?"052c-0-0":step==1?"052c-d-0":"052c-d-1",result?0:13,status);
  if(!result&&status==ERROR_ACCESS_DENIED)return fail(14,status);
  if(discover())return true;
  if(!result&&(error==12||error==11))return fail(13,status);
  return false;
 }
 void addTray(){
  SetLastError(0);
  tray=Shell_NotifyIconW(NIM_ADD,&icon)||Shell_NotifyIconW(NIM_MODIFY,&icon);
  DWORD status=tray?0:GetLastError();
  if(!tray){
   if(trayMiss++<4)log("tray-failed",50,status);
  }else{
   if(trayMiss)log("tray-recovered");
   trayMiss=0;
  }
  trayDue=now()+(trayMiss>3?15:2);
 }
 void control(){
  if(tray){
   if(IsWindowVisible(owner))ShowWindow(owner,SW_HIDE);
   controllerMinimized=false;
  }else if(!controllerMinimized){
   SetWindowTextW(owner,L"六月之约 · D50 托盘不可用，点击任务栏返回预览");
   controllerMinimized=true;
   ShowWindow(owner,SW_SHOWMINNOACTIVE);
   log("taskbar-control",50);
  }
 }
 void exportLog(){
  log("manual",error,nativeError);
  wchar_t path[MAX_PATH]{};
  auto n=GetModuleFileNameW(nullptr,path,MAX_PATH);
  path[MAX_PATH-1]=0;
  auto sep=wcsrchr(path,L'\\');
  if(n&&n<MAX_PATH&&sep){
   *sep=0;
   auto cmd=wstring(path)+L"\\Diagnostics.cmd";
   if((INT_PTR)ShellExecuteW(owner,L"open",cmd.c_str(),nullptr,path,SW_SHOWNORMAL)>32)return;
  }
  MessageBoxW(owner,L"无法运行诊断脚本。请打开 %LOCALAPPDATA%\\JunePromise-Pudong\\desktop-531.log。",title,MB_ICONINFORMATION);
 }
 void init(HWND h,const wstring& dir){
  owner=h;directory=dir;
  WNDCLASSW wc{};wc.lpfnWndProc=surface;wc.hInstance=GetModuleHandleW(nullptr);
  wc.lpszClassName=L"JunePromiseCanvas";wc.style=CS_OWNDC;
  classReady=RegisterClassW(&wc)!=0;
  if(!classReady)classError=GetLastError();
  wc.lpszClassName=L"JunePromiseLayerCanvas";wc.style=0;
  layerReady=RegisterClassW(&wc)!=0;
  if(!layerReady)layerError=GetLastError();
  icon.cbSize=sizeof(icon);icon.hWnd=h;icon.uID=1;
  icon.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;icon.uCallbackMessage=callback;
  icon.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(1));
  wcscpy(icon.szTip,L"六月之约 · 右键设置");
  addTray();
  WTSRegisterSessionNotification(h,NOTIFY_FOR_THIS_SESSION);
  powerEvent=RegisterPowerSettingNotification(h,&monitorPower,DEVICE_NOTIFY_WINDOW_HANDLE);
  auto file=dir+L"\\desktop.ini";
  auto get=[&](const wchar_t* key,int def){return int(GetPrivateProfileIntW(L"desktop",key,def,file.c_str()));};
  throttle=get(L"fullscreen",1);battery=get(L"battery",1);
  quiet=get(L"quiet",0);effects=get(L"effects",1);fill=get(L"fill",0);
  compatibility=get(L"compatibility",0)!=0;
  backend=std::clamp(get(L"backend",0),0,2);
  cap=std::clamp(get(L"cap",0),0,3);
  quality=std::clamp(get(L"quality",0),0,3);
  wchar_t name[64]{};
  GetPrivateProfileStringW(L"desktop",L"device",L"",name,64,file.c_str());
  device=name;
 }
 void store(){
  auto file=directory+L"\\desktop.ini";
  auto tmp=file+L".tmp";
  if(auto f=_wfopen(tmp.c_str(),L"wb")){
   int n=fprintf(f,"[desktop]\r\nfullscreen=%d\r\nbattery=%d\r\nquiet=%d\r\neffects=%d\r\nfill=%d\r\nquality=%d\r\ndevice=%ls\r\n",
    throttle,battery,quiet,effects,fill,quality,device.c_str());
   if(fprintf(f,"backend=%d\r\ncap=%d\r\ncompatibility=%d\r\n",backend,cap,int(compatibility))<0)n=-1;
   if(!fclose(f)&&n>0&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return;
  }
  MessageBoxW(owner,L"桌面选项保存失败",title,MB_ICONWARNING);
 }
 static constexpr auto runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
 bool startup(){
  DWORD bytes=0;
  return RegGetValueW(HKEY_CURRENT_USER,runKey,L"JunePromise",RRF_RT_REG_SZ,nullptr,nullptr,&bytes)==ERROR_SUCCESS;
 }
 void toggleStartup(){
  wchar_t path[MAX_PATH]{};
  DWORD size=GetModuleFileNameW(nullptr,path,MAX_PATH);
  if(!size||size>=MAX_PATH)return;
  wstring command=L"\""+wstring(path)+L"\" --wallpaper";
  LONG result=startup()?RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,L"JunePromise"):
    RegSetKeyValueW(HKEY_CURRENT_USER,runKey,L"JunePromise",REG_SZ,command.c_str(),DWORD((command.size()+1)*sizeof(wchar_t)));
  if(result!=ERROR_SUCCESS)MessageBoxW(owner,L"登录启动设置失败",title,MB_ICONWARNING);
 }
 bool suspended()const{return locked||disconnected||sleeping||screenOff;}
 void policy(){
  SYSTEM_POWER_STATUS power{};
  onBattery=battery&&GetSystemPowerStatus(&power)&&power.ACLineStatus==0;
  auto fg=GetForegroundWindow();
  RECT r{};
  covered=child&&throttle&&fg&&pid(fg)!=pid(parent)&&pid(fg)!=GetCurrentProcessId()&&
   !IsIconic(fg)&&GetWindowRect(fg,&r)&&r.left<=area.left&&r.top<=area.top&&r.right>=area.right&&r.bottom>=area.bottom;
 }
 void close(){
  detach();
  Shell_NotifyIconW(NIM_DELETE,&icon);
  if(powerEvent)UnregisterPowerSettingNotification(powerEvent);
  WTSUnRegisterSessionNotification(owner);
 }
};
