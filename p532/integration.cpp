// Standalone test EXE. Only the shell anchor, tray and HTTP transport
// are substituted. Never link fixture code into the wallpaper.
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <cassert>
#include <fstream>
#include <atomic>
static HWND shellFixture;
#define GetShellWindow() shellFixture
static BOOL noTray(){return FALSE;}
#define Shell_NotifyIconW(action,icon) noTray()
#undef NOMINMAX
#include "../src/app.cpp"
#undef Shell_NotifyIconW
#undef GetShellWindow
static std::string response;
static std::atomic<int> requests{0};
static std::string transport(meteo::Point){
 return ++requests==1?"":response;
}
static void cacheTest(){
 using namespace meteo;
 std::ifstream f("current.json");
 response.assign(std::istreambuf_iterator<char>(f),{});
 auto pos=response.find("\"time\":1798392600");assert(pos!=response.npos);
 time_t t=time(nullptr);response.replace(pos+7,10,std::to_string(t));
 Sample dry;assert(parse(response,t,dry)&&!dry.rain&&!dry.snow);
 auto directory=L"cache-"+std::to_wstring(GetCurrentProcessId());
 assert(CreateDirectoryW(directory.c_str(),nullptr));
 auto path=[&](Point p){
  auto id=p.id();return directory+L"\\grid-"+wstring(id.begin(),id.end())+L".json";
 };
 auto seed=[&](Point p,int age){
  FILE* out=_wfopen(path(p).c_str(),L"wb");assert(out);
  fprintf(out,"%lld\n%s",(long long)t-age,response.c_str());fclose(out);
 };
 seed(locations[0],40);seed(locations[1],50);seed(locations[2],2800);
 Station station;station.root=directory;Settings cfg;
 station.worker=std::thread([&]{station.loop(transport);});
 auto until=[&](auto ready,int count=200){
  while(count-->0){if(ready(station.get()))return;Sleep(10);}
  assert(false);
 };
 until([](Report r){return r.state==3&&r.cached;});
 auto r=station.get();assert(r.needsRefresh(t)&&r.sample.fresh(t));
 cfg.place=locations[1];station.set(cfg);
 until([&](Report a){return a.cached&&a.sample.fetched==t-50;});
 assert(requests==1);
 cfg.place=locations[2];station.set(cfg);
 until([](Report a){return a.state==1;});
 Sleep(200);
 assert(!station.get().sample.valid&&requests==1);
 puts("PASS HTTP failure, fresh cache, site change under 20s throttle, expired cache excluded");
 until([](Report a){return a.state==2&&!a.cached;},3000);
 assert(requests==2&&station.get().sample.fresh(time(nullptr)));
 assert(!station.get().needsRefresh(time(nullptr)));
 FILE* in=_wfopen(path(cfg.place).c_str(),L"rb");assert(in);
 char buf[8192];assert(fgets(buf,sizeof buf,in));
 size_t n=fread(buf,1,sizeof buf,in);fclose(in);
 assert(std::string(buf,n)==response);
 puts("PASS transport restored, parsed response and byte-exact disk cache");
 app.station.report=station.get();
}
static HWND make(const wchar_t* cls,HWND parent=nullptr){
 WNDCLASSW wc{};wc.lpfnWndProc=DefWindowProcW;wc.hInstance=GetModuleHandleW(nullptr);
 wc.lpszClassName=cls;wc.style=CS_OWNDC;assert(RegisterClassW(&wc));
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,cls,L"Test only",
  (parent?WS_CHILD:WS_POPUP)|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),
  GetSystemMetrics(SM_CYSCREEN),parent,nullptr,wc.hInstance,nullptr);
 assert(h);return h;
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);
 cacheTest();
 app.film=std::make_unique<Film>(artwork,size_t(artwork_end-artwork));
 app.scene=std::make_unique<light::Atmosphere>(*app.film);
 app.win=make(L"JP532");app.w=GetSystemMetrics(SM_CXSCREEN);app.h=GetSystemMetrics(SM_CYSCREEN);
 auto& d=app.desk;d.init(app.win,L".");d.device.clear();d.quality=1;
 app.calendar();app.epoch=app.lastDraw=now();
 auto step=[](double gap){app.render(app.lastDraw+gap);};
 auto& v=app.scene->field;auto& pane=app.scene->pane;
 auto dry=[&](){
  assert(!v.transition()&&v.channel==meteo::Grid);
  assert(!v.v.rain&&!v.v.storm&&!v.v.snow&&v.v.vis==20900);
  assert(!v.wet&&!v.cover&&!pane.credit&&!pane.residue);
  assert(pane.drops.empty()&&pane.fadingDrops.empty()&&pane.fadingDew.empty());
  for(float a:pane.dew)assert(!a);
 };
 app.switchScene(20270101,3);
 assert(app.current().channel==meteo::Astronomy);
 bell::invoke(227);bell::ui.snapshot();bell::invoke(234);bell::invoke(220);bell::ui.cancel();
 assert(!app.previewDate&&!app.trial&&app.current().channel==meteo::Grid);
 app.offline=true;bell::invoke(224);bell::key('R');assert(app.current().channel==meteo::Astronomy);
 app.offline=false;app.weather.live=0;bell::invoke(220);assert(!app.weather.live);
 bell::invoke(203);assert(app.weather.live&&app.current().channel==meteo::Grid);
 puts("PASS date, Auto, Esc, offline R, disabled sync, explicit Restore");
 auto back=make(L"WorkerW");shellFixture=make(L"Progman");make(L"SHELLDLL_DefView",shellFixture);
 assert(SetWindowPos(shellFixture,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE));
 for(int backend:{2,1}){
  if(backend==1&&(argc<2||strcmp(argv[1],"--gl")))continue;
  d.backend=backend;app.display.setup(app.win,1672,941,backend);
  for(bool mounted:{false,true}){
   if(mounted){d.wanted=true;d.restart();assert(d.attach()&&d.parent==back&&d.valid());}
   auto& target=mounted?d.canvas:app.display;
   for(int id=1;id<=9;id++){
    bell::invoke(220+id);step(.1);step(1.9);
    for(int n=0;n<6;n++)step(.1);
    assert(v.channel==id&&!v.transition());
    if(id==4||id==7)assert(!pane.drops.empty()&&v.wet>0);
    if(id==5)assert(v.cover>0);
    if(id%3==0)bell::key('R');else bell::invoke(id%3==1?220:203);
    step(.1);assert(v.transition());
    step(1.9);assert(v.transition());
    step(1.9);assert(v.transition());
    step(.1);dry();
    assert((target.rc!=nullptr)==(backend==1)&&app.scene->gpu==(backend==1));
    if(mounted)assert(d.valid());
    assert(app.station.get().sample.rain==0&&app.station.get().sample.vis==20900);
   }
   for(int i=0;i<27;i++){bell::invoke(221+i*7%9);step(.025);}
   bell::invoke(220);step(.025);step(3.975);dry();
   bell::invoke(227);step(2);app.pause(true);bell::key('R');step(.01);dry();app.pause(false);
   printf("PASS %s %s 9 trials to dry grid at 4s, 27 rapid switches, pause\n",
     mounted?"synthetic-WorkerW":"window",target.driver.c_str());
   if(mounted){d.detach();d.wanted=false;}
  }
  app.display.close();
 }
 d.close();DestroyWindow(shellFixture);DestroyWindow(back);DestroyWindow(app.win);return 0;
}
