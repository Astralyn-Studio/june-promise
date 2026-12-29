// Standalone Win32 fixture. Simulate a covering app via a fullscreen HWND
// from the system desktop. Never alter the shell of the test machine.
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
static bool cover=false;
#define GetForegroundWindow() (cover?GetDesktopWindow():nullptr)
#undef NOMINMAX
#define main weather_checks
#include "../p532/integration.cpp"
#undef main
#undef GetForegroundWindow
static int count=0;
static double begin,baseline,draw;
static void mark(const char* phase){
 double elapsed=now()-begin;
 printf("%s,%.3f,%.3f,%.3f,%d,%d,%d\n",phase,elapsed,100*(cpu()-baseline)/elapsed,
        app.lastDraw-draw,app.desk.covered,app.desk.suspended(),app.paused);
 begin=now();baseline=cpu();draw=app.lastDraw;
}
static void CALLBACK check(HWND,UINT,UINT_PTR,DWORD){
 auto& d=app.desk;
 switch(++count){
  case 1:mark("warmup");break;
  case 2:assert(app.lastDraw>draw);mark("playing");cover=true;d.next=0;break;
  case 3:assert(d.covered);mark("covered-entry");break;
  case 4:assert(d.covered&&app.lastDraw==draw);mark("covered");cover=false;d.next=0;break;
  case 5:assert(!d.covered&&app.lastDraw>draw);mark("resumed");app.pause(true);break;
  case 6:mark("paused-entry");break;
  case 7:assert(draw==app.lastDraw);mark("paused");app.pause(false);d.screenOff=true;break;
  case 8:assert(draw==app.lastDraw);mark("display-off");d.screenOff=false;d.locked=true;break;
  case 9:assert(draw==app.lastDraw);mark("locked");d.locked=false;d.sleeping=true;break;
  case 10:assert(draw==app.lastDraw);mark("suspend");d.sleeping=false;d.next=0;break;
  case 11:assert(draw<app.lastDraw);mark("awake");app.quit=true;break;
 }
}
int main(){
 setbuf(stdout,nullptr);
 app.film=std::make_unique<Film>(artwork,size_t(artwork_end-artwork));
 app.scene=std::make_unique<light::Atmosphere>(*app.film);
 app.win=make(L"JP55");app.w=GetSystemMetrics(SM_CXSCREEN);app.h=GetSystemMetrics(SM_CYSCREEN);
 auto& d=app.desk;d.init(app.win,L".");d.device.clear();d.quality=1;d.backend=2;d.throttle=true;
 app.offline=true;app.previewDate=20270621;app.fixedHour=17.5;app.trial=4;
 auto back=make(L"WorkerW");shellFixture=make(L"Progman");make(L"SHELLDLL_DefView",shellFixture);
 assert(SetWindowPos(shellFixture,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE));
 d.wanted=true;d.restart();assert(d.attach()&&d.parent==back&&d.valid());
 app.calendar();
 printf("phase,seconds,cpu_one_core,lastDraw_delta,covered,suspended,paused\n");
 begin=now();baseline=cpu();draw=app.lastDraw;
 auto timer=SetTimer(nullptr,0,2300,check);assert(timer);
 app.run();
 KillTimer(nullptr,timer);assert(count==11);
 d.close();DestroyWindow(shellFixture);DestroyWindow(back);DestroyWindow(app.win);
}
