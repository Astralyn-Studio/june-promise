void preview(bool settings=false){
 auto& desk=app.desk;
 desk.wanted=false;
 desk.detach();
 ShowWindow(app.win,SW_RESTORE);
 SetForegroundWindow(app.win);
 if(settings)bell::ui.go(4);
 app.dirty=true;
}
void wallpaper(){
 auto& desk=app.desk;
 if(desk.wanted)return;
 if(app.stats.active){
  MessageBoxW(app.win,L"请等待本次性能采样结束后再切换壁纸。",title,MB_ICONINFORMATION);
  return;
 }
 if(bell::ui.touched){bell::ui.persist();if(bell::ui.touched)return;}
 bell::ui.page=0;
 if(app.full)app.fullscreen();
 desk.wanted=true;
 desk.attempts=0;
 desk.next=0;
}
void updateDesktop(double t){
 auto& d=app.desk;
 if(t<d.next||d.suspended())return;
 d.next=t+1;
 if(!d.tray)d.addTray();
 if(d.wanted&&(!d.child||!d.valid()||!d.tray)){
  bool attached=d.attach();
  if(attached){
   d.attempts=0;
   ShowWindow(app.win,SW_HIDE);
   app.dirty=true;
  }else{
   d.log("retry");
   if(++d.attempts>=4){
    preview();
    app.caption();
    SetWindowTextW(app.win,L"六月之约 · 桌面宿主或托盘不可用，已回到预览　D 查看选项");
    d.log("fallback");
   }
  }
 }
 bool wasCovered=d.covered;
 d.policy();
 if(wasCovered&&!d.covered){
  app.dirty=true;
  if(app.scene)app.scene->last=-1e14;
 }
}
void desktopMenu(){
 auto& d=app.desk;
 HMENU menu=CreatePopupMenu(),monitors=CreatePopupMenu();
 d.monitors();
 auto item=[&](UINT id,const wchar_t* name,bool checked=false){
  AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,name);
 };
 item(1,d.wanted?L"返回窗口预览":L"设为桌面壁纸");
 item(2,L"打开风铃设置（窗口）");
 item(3,app.paused?L"继续播放":L"暂停播放");
 AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 AppendMenuW(monitors,MF_STRING|(d.device.empty()?MF_CHECKED:0),100,L"跟随主屏");
 for(size_t i=0;i<d.screens.size();i++){
  auto& s=d.screens[i];
  auto label=s.name+L"   "+std::to_wstring(s.rect.right-s.rect.left)+L" × "+std::to_wstring(s.rect.bottom-s.rect.top);
  AppendMenuW(monitors,MF_STRING|(d.device==s.name?MF_CHECKED:0),101+i,label.c_str());
 }
 AppendMenuW(menu,MF_POPUP,(UINT_PTR)monitors,L"壁纸显示器");
 HMENU quality=CreatePopupMenu();
 const wchar_t* labels[]={L"自动",L"1080p",L"2K · 1440p",L"4K · 2160p"};
 for(int i=0;i<4;i++)AppendMenuW(quality,MF_STRING|(d.quality==i?MF_CHECKED:0),50+i,labels[i]);
 AppendMenuW(menu,MF_POPUP,(UINT_PTR)quality,L"合成分辨率");
 HMENU engines=CreatePopupMenu(),rates=CreatePopupMenu();
 const wchar_t* modes[]={L"自动 · 软件设备用 GDI",L"OpenGL 分层",L"GDI 兼容"};
 for(int i=0;i<3;i++)AppendMenuW(engines,MF_STRING|(d.backend==i?MF_CHECKED:0),60+i,modes[i]);
 auto& current=d.child?d.canvas:app.display;
 AppendMenuW(menu,MF_POPUP,(UINT_PTR)engines,current.rc?(current.softwareGL?L"后端 · OpenGL 软件":L"后端 · OpenGL 分层"):L"后端 · GDI");
 const wchar_t* fps[]={L"跟随风铃设置",L"30 FPS · 高品质",L"20 FPS · 均衡",L"15 FPS · 限帧"};
 for(int i=0;i<4;i++)AppendMenuW(rates,MF_STRING|(d.cap==i?MF_CHECKED:0),70+i,fps[i]);
 AppendMenuW(menu,MF_POPUP,(UINT_PTR)rates,L"目标帧率");
 item(4,L"等比填充壁纸（关闭则适应）",d.fill);
 item(5,L"登录时启动壁纸",d.startup());
 item(6,L"全屏应用覆盖时暂停",d.throttle);
 item(7,L"电池供电时限帧",d.battery);
 item(8,L"低动效与节能",d.quiet);
 item(9,L"动态雨雪与水珠",d.effects);
 item(10,L"写入桌面诊断记录");
 AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 item(11,L"退出六月之约");
 POINT pt{};GetCursorPos(&pt);
 SetForegroundWindow(app.win);
 int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,app.win,nullptr);
 PostMessageW(app.win,WM_NULL,0,0);
 DestroyMenu(menu);
 if(!id)return;
 switch(id){
  case 1:if(d.wanted)preview();else wallpaper();return;
  case 2:preview(true);return;
  case 3:app.pause(!app.paused);return;
  case 4:d.fill=!d.fill;break;
  case 5:d.toggleStartup();return;
  case 6:d.throttle=!d.throttle;break;
  case 7:d.battery=!d.battery;break;
  case 8:d.quiet=!d.quiet;break;
  case 9:d.effects=!d.effects;break;
  case 10:d.log("manual");return;
  case 11:app.quit=true;return;
  default:
   if(id>=60&&id<=62){d.backend=id-60;app.finish.refresh=true;break;}
   if(id>=70&&id<=73){d.cap=id-70;break;}
   if(id>=50&&id<=53){d.quality=id-50;break;}
   if(id<100||size_t(id-100)>d.screens.size())return;
   d.device=id==100?L"":d.screens[id-101].name;
   d.detach();d.attempts=0;
 }
 d.store();d.next=0;app.dirty=true;
}
