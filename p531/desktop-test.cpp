// Run only on a test desktop. Create our own windows, never touch the real shell.
#define NOMINMAX
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <ctime>
#include <cassert>
#include "../src/present.hpp"
using std::wstring;
constexpr wchar_t title[]=L"Test";
double now(){return GetTickCount64()/1000.;}
static HWND mockShell;
static bool trayReady=false;
static int calls=0;
#define GetShellWindow() mockShell
static BOOL notify(){return trayReady;}
#define Shell_NotifyIconW(action,icon) notify()
#include "../src/desktop.hpp"
#undef Shell_NotifyIconW
#undef GetShellWindow
static LRESULT CALLBACK testproc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==0x52c){
  assert(h==mockShell);
  assert((calls==0&&!w&&!l)||(calls==1&&w==13&&!l)||(calls==2&&w==13&&l==1));
  ++calls;return 1;
 }
 return DefWindowProcW(h,m,w,l);
}
static HWND make(const wchar_t* name,HWND host=nullptr,bool child=false,int shrink=0){
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,name,L"JP test only",
      (child?WS_CHILD:WS_POPUP)|WS_DISABLED,0,0,GetSystemMetrics(SM_CXSCREEN)-shrink,
      GetSystemMetrics(SM_CYSCREEN),host,nullptr,GetModuleHandleW(nullptr),nullptr);
 assert(h);ShowWindow(h,SW_SHOWNOACTIVATE);return h;
}
static void top(HWND h){
 assert(SetWindowPos(h,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE));
}
static void safe(Desktop& d){
 assert(d.child&&d.valid()&&d.canvas.dc);
 assert((GetWindowLongW(d.child,GWL_STYLE)&(WS_DISABLED|WS_CHILD))==(WS_DISABLED|WS_CHILD));
 assert((GetWindowLongW(d.child,GWL_EXSTYLE)&(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT))==(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT));
 assert(SendMessageW(d.child,WM_NCHITTEST,0,0)==HTTRANSPARENT);
 assert(SendMessageW(d.child,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
}
static void foreignShell(Desktop& d){
 wchar_t exe[MAX_PATH]{};
 assert(GetModuleFileNameW(nullptr,exe,MAX_PATH));
 auto command=L"\""+wstring(exe)+L"\" --fixture";
 STARTUPINFOW si{};si.cb=sizeof(si);
 PROCESS_INFORMATION pi{};
 assert(CreateProcessW(exe,command.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi));
 mockShell=nullptr;
 for(int i=0;i<160&&!mockShell;i++){
  for(HWND h=FindWindowExW(nullptr,nullptr,L"Progman",nullptr);h;
      h=FindWindowExW(nullptr,h,L"Progman",nullptr))
   if(Desktop::pid(h)==pi.dwProcessId&&Desktop::view(h))mockShell=h;
  Sleep(25);
 }
 assert(mockShell&&Desktop::pid(mockShell)!=GetCurrentProcessId());
 d.restart();d.backend=2;
 assert(d.attach()&&d.layout==Desktop::Classic);safe(d);
 assert(Desktop::pid(d.parent)==pi.dwProcessId);
 DWORD old=d.shellPid;d.shellPid=GetCurrentProcessId();assert(!d.valid());d.shellPid=old;
 d.detach();assert(IsWindow(mockShell));
 assert(PostMessageW(mockShell,WM_CLOSE,0,0));
 assert(WaitForSingleObject(pi.hProcess,10000)==WAIT_OBJECT_0);
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 mockShell=nullptr;
 puts("PASS separate process synthetic host, PID mismatch rejected, clean return");
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);
 for(auto name:{L"Progman",L"WorkerW",L"SHELLDLL_DefView",L"JPTestControl"}){
  WNDCLASSW wc{};wc.lpfnWndProc=testproc;wc.hInstance=GetModuleHandleW(nullptr);
  wc.lpszClassName=name;
  assert(RegisterClassW(&wc));
 }
 if(argc==2&&!strcmp(argv[1],"--fixture")){
  HWND background=make(L"WorkerW");
  mockShell=make(L"Progman");
  top(mockShell);make(L"SHELLDLL_DefView",mockShell,true);
  for(int i=0;i<1200&&IsWindow(mockShell);i++){
   MSG m;
   while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE))DispatchMessageW(&m);
   Sleep(25);
  }
  DestroyWindow(background);
  return 0;
 }
 HWND owner=make(L"JPTestControl");
 Desktop d;d.init(owner,L".");d.backend=2;d.device.clear();d.wanted=true;
 assert(!d.tray&&!d.attach()&&d.error==10);
 mockShell=make(L"Progman");
 for(int i=0;i<4;i++)assert(!d.attach()&&d.error==11&&!d.child);
 assert(calls==3);puts("PASS no shell, missing DefView, bounded 052c variants");
 d.restart();
 HWND front=make(L"WorkerW",mockShell);
 HWND icons=make(L"SHELLDLL_DefView",front,true);
 HWND good=make(L"WorkerW",mockShell);
 HWND small=make(L"WorkerW",mockShell,false,50);
 HWND hidden=make(L"WorkerW",mockShell);ShowWindow(hidden,SW_HIDE);
 top(good);top(small);top(front);
 assert(GetParent(icons)==front);
 assert(GetWindow(good,GW_OWNER)==mockShell);
 HWND anchor=mockShell;
 mockShell=front;
 assert(d.attach()&&d.parent==good&&d.layout==Desktop::Classic&&!d.tray);
 mockShell=anchor;
 safe(d);d.control();assert(d.controllerMinimized&&IsIconic(owner));
 auto first=d.child;trayReady=true;d.addTray();d.control();
 assert(d.tray&&!d.controllerMinimized&&!IsWindowVisible(owner)&&d.child==first);
 puts("PASS owned WorkerW, small/hidden candidates, no list control, tray recovery, input transparency");
 top(good);assert(!d.valid());top(front);assert(d.valid());
 SetWindowPos(d.child,nullptr,2,0,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
 assert(d.valid());
 SetWindowPos(d.child,nullptr,4,0,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
 assert(!d.valid()&&d.verify(true)==23);
 d.detach();assert(!IsWindow(first));
 RECT a{-1920,-200,0,880},b{-1921,-199,1,880};
 assert(Desktop::closeRect(a,b));b.top=-196;assert(!Desktop::closeRect(a,b));
 puts("PASS wrong z-order rejected, 2px limit, negative coordinates, clean detach");
 DestroyWindow(good);DestroyWindow(hidden);DestroyWindow(small);
 d.requestStep=3;
 assert(d.attach()&&d.parent==mockShell&&d.layout==Desktop::Legacy);safe(d);d.detach();
 DestroyWindow(front);DestroyWindow(mockShell);
 puts("PASS lower Progman fallback");
 mockShell=make(L"Progman");
 SetWindowLongPtrW(mockShell,GWL_EXSTYLE,GetWindowLongPtrW(mockShell,GWL_EXSTYLE)|WS_EX_NOREDIRECTIONBITMAP);
 HWND base=make(L"WorkerW",mockShell,true);
 icons=make(L"SHELLDLL_DefView",mockShell,true);top(icons);
 d.restart();d.backend=1;
 assert(d.attach()&&d.layout==Desktop::Raised&&d.back==base&&!d.canvas.rc);safe(d);
 assert(Desktop::above(icons,d.child)&&Desktop::above(d.child,base));
 DestroyWindow(mockShell);mockShell=nullptr;
 assert(!d.valid()&&!d.child&&!d.canvas.dc);
 puts("PASS raised hierarchy, forced GDI, destruction invalidates canvas");
 mockShell=make(L"Progman");
 good=make(L"WorkerW");top(mockShell);
 icons=make(L"SHELLDLL_DefView",mockShell,true);
 d.backend=0;d.compatibility=true;
 for(int i=0;i<15;i++){
  d.restart();assert(d.attach()&&d.parent==good&&!d.canvas.rc);safe(d);
  first=d.child;d.detach();assert(!IsWindow(first)&&!d.canvas.dc);
 }
 d.screenOff=true;assert(d.suspended());d.locked=true;d.screenOff=false;assert(d.suspended());
 d.sleeping=true;d.locked=false;assert(d.suspended());d.sleeping=false;d.disconnected=true;
 assert(d.suspended());d.disconnected=false;assert(!d.suspended());
 puts("PASS display, lock, sleep and disconnect gates (synthetic flags)");
 puts("PASS replacement shell, 15 remounts and GDI compatibility");
 d.compatibility=false;d.backend=1;d.canvas.simulateInitFailure=true;
 assert(d.attach()&&!d.canvas.rc);safe(d);d.detach();
 d.canvas.simulateInitFailure=false;
 assert(d.attach());safe(d);printf("PASS forced init fallback and GL request, actual %s\n",d.canvas.driver.c_str());
 d.detach();
 DestroyWindow(mockShell);DestroyWindow(good);
 foreignShell(d);
 d.close();DestroyWindow(owner);
}
