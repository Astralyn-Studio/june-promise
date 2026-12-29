#pragma once
#include "weather.hpp"
#include <winhttp.h>
#include <thread>
#include <mutex>
#include <condition_variable>
namespace meteo {
struct Internet{
 HINTERNET h;
 ~Internet(){if(h)WinHttpCloseHandle(h);}
};
inline std::string fetch(Point p){
 Internet client{WinHttpOpen(L"JunePromise/0.6.3.2 (personal desktop)",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
 if(!client.h)return {};
 WinHttpSetTimeouts(client.h,3500,4000,4000,5000);
 Internet server{WinHttpConnect(client.h,L"api.open-meteo.com",443,0)};
 if(!server.h)return {};
 auto path=p.path();std::wstring url(path.begin(),path.end());
 Internet request{WinHttpOpenRequest(server.h,L"GET",url.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
 auto h=request.h;
 if(!h||!WinHttpSendRequest(h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(h,nullptr))return {};
 DWORD code=0,len=sizeof code;
 if(!WinHttpQueryHeaders(h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&len,nullptr)||code!=200)return {};
 std::string body;char buf[4096];DWORD got;
 while(body.size()<65536&&WinHttpReadData(h,buf,sizeof buf,&got)){
  if(!got)return body;
  body.append(buf,got);
 }
 return {};
}
struct Settings{
 Point place;int live=1,drops=1,flash=0,power=100,open=1;
};
struct Report{
 Sample sample;int state=0;bool cached=false;
 bool needsRefresh(long long now)const{
  return state!=1&&(cached||!sample.fresh(now)||now-sample.fetched>=pollSeconds(sample,sample));
 }
};
struct Station{
 std::wstring root;
 std::mutex lock;std::condition_variable signal;
 std::thread worker;bool stop=false,wake=true;
 Settings config;Report report;
 void set(Settings c,bool force=false){
  std::lock_guard<std::mutex> hold(lock);
  bool moved=!(config.place==c.place);
  if(moved)report={};
  if(moved||config.live!=c.live||force){wake=true;signal.notify_one();}
  config=c;
 }
 Report get(){std::lock_guard<std::mutex> hold(lock);return report;}
 void start(const std::wstring& folder,Settings c){
  root=folder;config=c;
  worker=std::thread([this]{loop();});
 }
 ~Station(){
  {std::lock_guard<std::mutex> hold(lock);stop=true;signal.notify_one();}
  if(worker.joinable())worker.join();
 }
 void loop(std::string (*request)(Point)=fetch){
  std::unique_lock<std::mutex> hold(lock);
  auto next=std::chrono::steady_clock::now(),limit=next;
  int retry=30;
  while(!stop){
   signal.wait_until(hold,next,[this]{return stop||wake;});
   if(stop)return;
   using namespace std::chrono;
   wake=false;
   if(!config.live){report.state=0;next=steady_clock::now()+hours(1);continue;}
   auto point=config.place;
   // The network rate limit must never delay a local cache hit.
   auto id=point.id();auto file=root+L"\\grid-"+std::wstring(id.begin(),id.end())+L".json";
   bool readCache=!report.sample.fresh(time(nullptr));report.state=1;
   hold.unlock();
   if(readCache){
    if(auto f=_wfopen(file.c_str(),L"rb")){
     long long fetched=0;char b[65536];
     int ok=fscanf(f,"%lld\n",&fetched);
     auto len=fread(b,1,sizeof b,f);fclose(f);
     Sample w;auto now=time(nullptr);
     if(ok==1&&parse(std::string(b,len),now,w)){
      w.fetched=fetched;
      hold.lock();
      if(config.live&&config.place==point&&w.fresh(now)){report.sample=w;report.cached=true;}
      hold.unlock();
     }
    }
   }
   hold.lock();
   if(stop||!config.live||!(config.place==point))continue;
   if(steady_clock::now()<limit){next=limit;continue;}
   hold.unlock();
   auto body=request(point);Sample data;
   bool good=parse(body,time(nullptr),data);
   if(good){
    auto tmp=file+L".tmp";
    if(auto f=_wfopen(tmp.c_str(),L"wb")){
     int n=fprintf(f,"%lld\n%s",data.fetched,body.c_str());
     if(fclose(f)==0&&n>0)MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
    }
   }
   hold.lock();
   limit=steady_clock::now()+seconds(20);
   if(!(config.place==point)||!config.live){
    next=steady_clock::now()+seconds(20);retry=30;
    continue;
   }
   int interval=good?pollSeconds(report.sample,data):retry;
   if(good)report={data,2,false};
   else{report.state=3;report.cached=report.sample.valid!=0;}
   next=steady_clock::now()+seconds(interval);
   retry=good?30:std::min(600,retry*2);
  }
 }
};
}
