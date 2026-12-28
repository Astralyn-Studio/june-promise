#pragma once
#include "trace.hpp"
#include <condition_variable>
#include <thread>
#include <mutex>
// One persistent partner, always joined at each pass boundary.
// Only disjoint pixel ranges are written. No interaction with Win32/GL.
struct JunePair {
 std::mutex gate;
 std::condition_variable signal;
 void (*task)(void*)=nullptr;
 void* param=nullptr;
 bool stop=false;
 std::thread worker;
 JunePair(){
  if(std::thread::hardware_concurrency()>1)try{
   worker=std::thread([this]{
    std::unique_lock<std::mutex> lock(gate);
    for(;;){
     signal.wait(lock,[this]{return stop||task;});
     if(stop)return;
     lock.unlock();
     task(param);
     lock.lock();task=nullptr;signal.notify_one();
    }
   });
  }catch(...){}
 }
 ~JunePair(){
  if(!worker.joinable())return;
  {std::lock_guard<std::mutex> lock(gate);stop=true;signal.notify_one();}
  worker.join();
 }
 template<class F> void pass(int n,F fn){
  if(n<150||!worker.joinable()){fn(0,n);return;}
  int m=n/2;
  auto other=[&]{fn(0,m);};
  std::unique_lock<std::mutex> lock(gate);
  param=&other;
  task=[](void* p){(*static_cast<decltype(other)*>(p))();};
  signal.notify_one();lock.unlock();
  fn(m,n);
  auto start=meter::enabled?meter::Watch::now():meter::boot;
  lock.lock();signal.wait(lock,[this]{return !task;});
  if(meter::enabled)meter::row[12]+=meter::ms(start);
 }
};
