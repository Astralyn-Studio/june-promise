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
 static bool above(HWND first,HWND second){
  for(HWND w=GetWindow(first,GW_HWNDNEXT);w;w=GetWindow(w,GW_HWNDNEXT))
   if(w==second)return true;
  return false;
 }
 bool valid()const{
  auto shell=GetShellWindow();
  DWORD p=pid(shell);
  if(!p||!type(shell,L"Progman")||pid(parent)!=p||pid(icons)!=p||pid(back)!=p||
     !type(icons,L"SHELLDLL_DefView")||!type(back,L"WorkerW")||
     !FindWindowExW(icons,nullptr,L"SysListView32",nullptr)||!IsWindowVisible(parent))return false;
  HWND front=GetParent(icons);
  if(pid(front)!=p)return false;
  if(child){
   RECT rect{};
   if(GetParent(child)!=parent||pid(child)!=GetCurrentProcessId()||
      !GetWindowRect(child,&rect)||!EqualRect(&area,&rect))return false;
  }
  if(parent==shell)
   return front==shell&&GetParent(back)==shell&&above(icons,back)&&
          (!child||(above(icons,child)&&above(child,back)));
  return parent==back&&!GetParent(back)&&(front==shell||type(front,L"WorkerW"))&&above(front,back);
 }
 bool discover(){
  HWND shell=GetShellWindow();
  if(!type(shell,L"Progman"))return false;
  for(HWND w=GetTopWindow(nullptr);w;w=GetWindow(w,GW_HWNDNEXT)){
   if(pid(w)!=pid(shell)||(w!=shell&&!type(w,L"WorkerW")))continue;
   icons=FindWindowExW(w,nullptr,L"SHELLDLL_DefView",nullptr);
   if(!icons)continue;
   // Raised desktop: an existing background sibling lives under Progman.
   if(w==shell){
    parent=shell;
    back=FindWindowExW(shell,nullptr,L"WorkerW",nullptr);
    if(valid())return true;
   }
   // Classic layout: the first Explorer WorkerW below the icon host.
   for(HWND h=GetWindow(w,GW_HWNDNEXT);h;h=GetWindow(h,GW_HWNDNEXT)){
    if(pid(h)!=pid(shell)||!type(h,L"WorkerW")||!IsWindowVisible(h))continue;
    parent=back=h;
    return !FindWindowExW(h,nullptr,L"SHELLDLL_DefView",nullptr)&&valid();
   }
  }
  return false;
 }
 void log(const char* label){
  auto path=directory+L"\\desktop.log";
  WIN32_FILE_ATTRIBUTE_DATA info{};
  bool rotate=GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info)&&info.nFileSizeLow>262144;
  if(auto f=_wfopen(path.c_str(),rotate?L"wb":L"ab")){
   fprintf(f,"%lld %s shell=%p icons=%p background=%p parent=%p child=%p actual=%p pid=%lu valid=%d tray=%d rect=%ld,%ld,%ld,%ld\r\n",
    (long long)time(nullptr),label,GetShellWindow(),icons,back,parent,child,child?GetParent(child):nullptr,
    pid(parent),int(valid()),int(tray),area.left,area.top,area.right,area.bottom);
   fclose(f);
  }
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
   self->child=nullptr;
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
  if(child&&pid(child)==GetCurrentProcessId())DestroyWindow(child);
  child=nullptr;
 }
 bool attach(){
  detach();
  monitors();
  if(screens.empty()||!tray)return false;
  area=screens[0].rect;
  for(auto& s:screens)if(device==s.name)area=s.rect;
  if(!discover()){
   HWND shell=GetShellWindow();
   if(!type(shell,L"Progman"))return false;
   // Undocumented request for the Shell to split its wallpaper surface.
   // Success is determined solely by a new enumeration.
   DWORD_PTR status=0;
   SendMessageTimeoutW(shell,0x052c,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,500,&status);
   if(!discover())return false;
  }
  RECT local=area,bounds{},intersection{};
  MapWindowPoints(HWND_DESKTOP,parent,(POINT*)&local,2);
  if(!GetClientRect(parent,&bounds)||!IntersectRect(&intersection,&bounds,&local)||!EqualRect(&intersection,&local))return false;
  child=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,L"JunePromiseCanvas",L"",
   WS_CHILD|WS_DISABLED|WS_CLIPSIBLINGS,local.left,local.top,local.right-local.left,local.bottom-local.top,
   parent,nullptr,GetModuleHandleW(nullptr),this);
  if(!child)return false;
  if(!SetWindowPos(child,parent==back?HWND_BOTTOM:icons,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE)||!valid()){
   detach();return false;
  }

  canvas.setup(child,1672,941,backend);
  if(!canvas.dc){detach();return false;}
  ShowWindow(child,SW_SHOWNOACTIVATE);
  dirty=true;log("attached");
  return true;
 }
 void addTray(){
  tray=Shell_NotifyIconW(NIM_ADD,&icon)||Shell_NotifyIconW(NIM_MODIFY,&icon);
 }
 void init(HWND h,const wstring& dir){
  owner=h;directory=dir;
  WNDCLASSW wc{};wc.lpfnWndProc=surface;wc.hInstance=GetModuleHandleW(nullptr);
  wc.lpszClassName=L"JunePromiseCanvas";wc.style=CS_OWNDC;
  RegisterClassW(&wc);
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
   if(fprintf(f,"backend=%d\r\ncap=%d\r\n",backend,cap)<0)n=-1;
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
