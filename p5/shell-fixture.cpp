// Test two synthetic window trees in a disposable Wine prefix. No Shell is
// modified. The production header sees a local window as GetShellWindow().
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <cstdio>
#include <ctime>
#include <cassert>
#include "../src/present.hpp"
using std::wstring;
constexpr wchar_t title[]=L"Fixture";
static HWND fixture;
#define GetShellWindow() fixture
#include "../src/desktop.hpp"
#undef GetShellWindow

static HWND make(const wchar_t* name,HWND owner=nullptr){
 DWORD style=WS_VISIBLE|(owner?WS_CHILD:WS_POPUP);
 auto h=CreateWindowW(name,L"",style,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),
                      owner,nullptr,GetModuleHandleW(nullptr),nullptr);
 assert(h);
 return h;
}
int main(){
 SetProcessDPIAware();
 for(auto name:{L"Progman",L"WorkerW",L"SHELLDLL_DefView",L"SysListView32",L"JunePromiseCanvas"}){
  WNDCLASSW wc{};
  wc.lpszClassName=name;
  wc.lpfnWndProc=wcscmp(name,L"JunePromiseCanvas")==0?Desktop::surface:DefWindowProcW;
  wc.hInstance=GetModuleHandleW(nullptr);
  RegisterClassW(&wc);
 }
 for(bool raised:{false,true}){
  Desktop d;
  d.directory=L".";
  d.tray=true;
  fixture=make(L"Progman");
  HWND background=make(L"WorkerW",raised?fixture:nullptr);
  HWND front=raised?fixture:make(L"WorkerW");
  HWND icons=make(L"SHELLDLL_DefView",front);
  assert(!d.discover());
  auto list=make(L"SysListView32",icons);
  SetWindowPos(background,HWND_BOTTOM,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
  for(int i=0;i<12;i++){
   assert(d.attach()&&d.child&&d.valid()&&IsWindowVisible(d.child));
   assert(GetParent(d.child)==(raised?fixture:background));
   assert(SendMessageW(d.child,WM_NCHITTEST,0,0)==HTTRANSPARENT);
   assert(SendMessageW(d.child,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
   auto surface=d.child;
   d.detach();
   assert(!IsWindow(surface)&&IsWindow(list));
  }
  assert(d.attach());
  DestroyWindow(list);
  assert(!d.valid());
  DestroyWindow(d.parent);
  assert(!d.child&&!d.canvas.dc);
  if(!raised){DestroyWindow(front);DestroyWindow(fixture);}
  printf("synthetic %s: reject missing list, 12 attach/detach, input passthrough, invalidation and parent loss passed\n",raised?"raised":"classic");
 }
}
