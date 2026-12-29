#pragma once
namespace bell {
void pin(int date,int minute){app.switchScene(date,clamp(minute,0,1439)/60.);}
void advance(int n){
 int m=ui.month;
 int tick=clamp(m/100*12+m%100-1+n,1970*12,(ui.calMode?2999:9999)*12+11);
 ui.month=tick/12*100+tick%12+1;
}
void boardDirty(){app.calendar(true);ui.touched=true;}
void drag(int id,float x,float y){
 auto& o=app.opt;
 if(id==Timeline)pin(ui.date,int(round((x-708)*3)));
 else if(id==Compass){
   if(sq(x-403)+sq(y-426)>32*32){
    app.bearing=(360+int(round(atan2(x-403,426-y)/sun::rad)))%360;ui.touched=true;
   }
 }else if(id>=Scale&&id<=PosY){
   float f=sat((x-717)/390);
   if(id==Scale)o.scale=int(84+19*f+.5);
   if(id==PosX)o.dx=int(round(44*f-22));
   if(id==PosY)o.dy=int(round(12*f-6));
   boardDirty();
 }
 app.dirty=true;
}
bool applyInput(){
 int id=ui.edit;if(!id)return true;
 wstring s=ui.typed;
 if(s.empty()){
  if(id==Exam){app.pref.examTime=-1;ui.touched=true;}
  ui.edit=0;return true;
 }
 if(id==214||id==215){
  wchar_t* end=nullptr;double v=wcstod(s.c_str(),&end);
  if(end==s.c_str()||*end||!std::isfinite(v)||fabs(v)>(id==214?89:180)){ui.say(L"请检查经纬度");return false;}
  (id==214?app.weather.place.lat:app.weather.place.lon)=int(round(v*1e5));
  ui.edit=0;ui.touched=true;ui.typed.clear();app.synchronize();return true;
 }
 int n=_wtoi(s.c_str());
 bool ok=false;
 if(id==Date||id==First){
  ok=s.size()==8&&dateSerial(n)>=0&&(id==First||n<30000000);
  if(ok){
   if(id==First){app.opt.target=n;boardDirty();}else pin(n,ui.minute);
   ui.month=n/100;ui.calMode=0;
  }
 }else if(id==Clock||id==Exam){
  ok=(s.size()==3||s.size()==4)&&n<2400&&n%100<60;
  if(ok){
   int m=n/100*60+n%100;
   if(id==Clock)pin(ui.date,m);else{app.pref.examTime=m;ui.touched=true;}
  }
 }else if(id==Horizon){
  ok=s.size()<=2&&n>=0&&n<=89;
  if(!ok){ui.say(L"请输入 0 至 89 的整数");return false;}
  app.horizon=n;ui.touched=true;
 }else if(id==Bearing){
  ok=s.size()<=3&&n<=359;if(ok){app.bearing=n;ui.touched=true;}
 }
 if(!ok){ui.say(id==First||id==Date?L"日期无效，请输入八位年月日":id==Bearing?L"请输入 0 至 359 的整数":L"请按 24 小时制输入时分");return false;}
 ui.edit=0;ui.typed.clear();ui.info.clear();app.dirty=true;return true;
}
// Trial selection is a session command, independent of the panel's
// transactional settings. Esc must not resurrect a dismissed trial.
void automatic(bool enable){
 bool disabled=!app.weather.live;
 app.restoreLive(enable);
 if(disabled&&app.weather.live&&ui.page)ui.touched=true;
}
void invoke(int id){
 app.dirty=true;
 if(id>=Cal&&id<=Cal+31){
  int date=ui.month*100+id-Cal;
  if(dateSerial(date)<0)return;
  if(ui.calMode)pin(date,ui.minute);
  else {app.opt.target=date;boardDirty();}
  ui.calMode=ui.edit=0;ui.info.clear();return;
 }
 if(ui.calMode&&!(id>=Prev&&id<=NextYear)){
  ui.calMode=ui.edit=0;ui.typed.clear();return;
 }
 if(id==Close){if(applyInput())ui.close();return;}
 if(!applyInput())return;
 if(id==240){desktopMenu();return;}
 if(id==241){ui.go(10);return;}
 if(id==242){app.perf.retest();ui.say(L"关闭面板后重新检测，保留手动设置");return;}
 if(id==243){app.exportPerformance();return;}
 if(id==244){
  auto& d=app.desk;
  d.quality=d.cap=d.backend=0;d.quiet=false;d.effects=true;d.battery=d.throttle=true;
  d.compatibility=d.forceGdi=false;d.store();d.next=0;app.pref.rate=30;
  app.perf.retest();ui.touched=true;ui.persist();return;
 }
 if(id==245){ui.go(4);return;}
 if(id==200||id==201){ui.go(id==200?9:3);return;}
 if(id==214||id==215){ui.edit=id;ui.typed.clear();return;}
 if(id>=202|| (id==Reset&&ui.page==9)){
  auto &w=app.weather;
  if(id==Reset){w={};w.place=app.localPoint;automatic(false);ui.touched=true;return;}
  if((id==202||id==204)&&app.offline){ui.say(L"离线启动");return;}
  if(id==202&&!w.live){ui.say(L"请先开启天气同步");return;}
  if(id==203||id==220){automatic(id==203);return;}
  if(id>=221&&id<=229){app.trial=id-220;return;}
  if(id==204)w.live=!w.live;
  if(id==209)w.place=app.localPoint;
  if(id>=210&&id<=213)w.place=meteo::locations[id-210];
  if(id>=230&&id<=232)w.power=(id-229)*50;
  if(id==233)w.open=!w.open;
  if(id==234)w.drops=!w.drops;
  if(id==235)w.flash=!w.flash;
  app.synchronize(id==202);ui.touched=true;return;
 }
 if(id>=1&&id<=7){ui.go(id);return;}
 if(id>=Prev&&id<=NextYear){int d[]={-1,1,-12,12};advance(d[id-Prev]);return;}
 if(id>=Menu&&id<Menu+8){
  int target[]={1,2,7,0,0,0,5,0};
  if(target[id-Menu]){ui.go(target[id-Menu]);return;}
  if(id==Menu+3)automatic(true);
  if(id==Menu+4)app.pause(!app.paused);
  if(id==Menu+5)app.fullscreen();
  if(id==Menu+7)app.quit=true;
  ui.close();return;
 }
 auto& p=app.pref;
 if(id>=Preset&&id<=Preset+2){
  int date[]={20270101,20270321,20270621};
  pin(date[id-Preset],ui.minute);return;
 }
 if(id>=Lamp&&id<Lamp+3){app.lamps=id-Lamp;ui.touched=true;return;}
 if(id>=Rate&&id<Rate+3){int hz[]={15,24,30};p.rate=hz[id-Rate];ui.touched=true;return;}
 if(id>=Theme&&id<Theme+3){p.theme=id-Theme;ui.touched=true;return;}
 switch(id){
 case Clock:case Date:case First:case Bearing:case Horizon:case Exam:
  ui.edit=id;ui.typed.clear();
  if(id==Date){ui.calMode=1;ui.month=ui.date/100;}
  break;
 case Show:app.opt.visible=!app.opt.visible;boardDirty();break;
 case Clear:app.opt.target=0;p.examTime=-1;boardDirty();break;
 case Reset:
  if(ui.page==1){app.opt=Options{};p.examTime=-1;boardDirty();}
  if(ui.page==3){app.bearing=app.localBearing;app.horizon=0;app.lamps=0;app.pause(false);}
  if(ui.page==4){p.rate=30;p.glass=1;p.motion=1;p.startFull=0;}
  if(ui.page==5){p.contrast=0;p.theme=0;p.fade=1;p.startFull=0;p.motion=1;}
  ui.touched=true;break;
 case Save:ui.persist();break;
 case Live:automatic(false);break;
 case Back:automatic(true);break;
 case Trial:pin(ui.date,ui.minute);break;
 case RunDay:app.switchScene(ui.date);app.pause(false);ui.go(2);break;
 case More:ui.go(7);break;
 case Animation:app.pause(!app.paused);break;
 case Full:app.fullscreen();break;
 case Motion:p.motion=!p.motion;ui.touched=true;break;
 case Contrast:p.contrast=!p.contrast;ui.touched=true;break;
 case Frost:p.glass=!p.glass;ui.touched=true;break;
 case Fade:p.fade=!p.fade;ui.touched=true;break;
 case StartFull:p.startFull=!p.startFull;ui.touched=true;break;
 case Sample:if(!app.stats.active){app.stats.begin(30);app.caption();ui.say(L"开始采样，30 秒后自动保存");}break;
 }
}
void nudge(int id,int d){
 app.dirty=true;
 if(id==Timeline||id==Clock)pin(ui.date,ui.minute+d);
 if(id==Horizon){app.horizon=clamp(app.horizon+d,0,89);ui.touched=true;}
 if(id==Bearing||id==Compass){app.bearing=(app.bearing+360+d)%360;ui.touched=true;}
 if(id==Scale)app.opt.scale=clamp(app.opt.scale+d,84,103);
 if(id==PosX)app.opt.dx=clamp(app.opt.dx+d,-22,22);
 if(id==PosY)app.opt.dy=clamp(app.opt.dy+d,-6,6);
 if(id>=Scale&&id<=PosY)boardDirty();
}
void key(int k){
 app.dirty=true;
 if(k==VK_ESCAPE){
  if(ui.edit||ui.calMode){ui.edit=ui.calMode=0;ui.info.clear();}
  else if(ui.page)ui.close(true);else if(app.full)app.fullscreen();
  return;
 }
 if(ui.page&&ui.edit&&k!=VK_F11){
  if(k==VK_RETURN){applyInput();return;}
  if(k==VK_BACK){if(!ui.typed.empty())ui.typed.pop_back();return;}
  if(k=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){ui.typed.clear();return;}
  if(k!=VK_TAB)return;
  if(!applyInput())return;
  ui.calMode=0;
 }
 if(ui.page){
  if(k==VK_TAB||(ui.page==8&&(k==VK_DOWN||k==VK_UP))){
   int n=int(ui.hits.size());if(!n)return;
   int i=0;while(i<n&&ui.hits[i].id!=ui.focus)i++;
   bool back=(GetKeyState(VK_SHIFT)&0x8000)||k==VK_UP;
   ui.focus=ui.hits[i==n?(back?n-1:0):(i+n+(back?-1:1))%n].id;return;
  }
  if(k==VK_RETURN||(k==VK_SPACE&&ui.focus)){
   if(ui.focus)invoke(ui.focus);else if(ui.page==7)ui.close();else if(ui.touched)ui.persist();return;
  }
  if(k==VK_LEFT||k==VK_RIGHT||k==VK_DOWN||k==VK_UP){
   int step=(k==VK_LEFT||k==VK_DOWN)?-1:1;
   nudge(ui.focus?ui.focus:ui.page==2?Timeline:ui.page==3?Compass:0,step*((GetKeyState(VK_SHIFT)&0x8000)?10:1));return;
  }
 }
 switch(k){
 case VK_F11:app.fullscreen();break;
 case VK_F1:ui.go(6);break;
 case 'D':desktopMenu();break;
 case 'T':ui.go(2);break;
 case 'S':ui.go(1);break;
 case VK_F7:ui.go(7);break;
 case 'W':ui.go(9);break;
 case 'R':automatic(true);break;
 case '1':case '2':case '3':app.switchScene(k=='1'?20270101:k=='2'?20270321:20270621);break;
 case VK_SPACE:app.pause(!app.paused);break;
 case VK_F9:ui.go(10);break;
 case VK_F8:if(!app.stats.active){app.pause(false);invoke(Sample);}break;
 case 'Q':if(!ui.page)app.quit=true;break;
 }
}
bool message(HWND h,UINT m,WPARAM a,LPARAM b){
 if(m==WM_KEYDOWN){
  if(!(b&(1LL<<30))||a==VK_BACK||a==VK_LEFT||a==VK_RIGHT||a==VK_UP||a==VK_DOWN)key(int(a));
  return true;
 }
 if(m==WM_CHAR){
  if(ui.edit==214||ui.edit==215){
   if((a==L'-'||a==L'.'||(a>=L'0'&&a<=L'9'))&&ui.typed.size()<10){ui.typed+=wchar_t(a);app.dirty=true;}
   return true;
  }
  if(ui.edit&&a>=L'0'&&a<=L'9'&&ui.typed.size()<8){ui.typed+=wchar_t(a);app.dirty=true;}
  return true;
 }
 if(m==WM_CAPTURECHANGED||m==WM_KILLFOCUS){ui.held=0;return false;}
 POINT pt{GET_X_LPARAM(b),GET_Y_LPARAM(b)};
 if(m==WM_MOUSEWHEEL||m==WM_CONTEXTMENU)ScreenToClient(h,&pt);
 auto v=fit(app.w,app.h);
 float x=(pt.x-v.x)*1440.f/max(1,v.w),y=(pt.y-v.y)*810.f/max(1,v.h);
 if(m==WM_CONTEXTMENU){
  if(ui.page){ui.close();return true;}
  if(b==-1){x=1070;y=174;}
  ui.menuX=clamp(x,15.f,1107.f);ui.menuY=clamp(y,18.f,324.f);ui.go(8);return true;
 }
 if(!ui.page){if(m==WM_LBUTTONDBLCLK){app.fullscreen();return true;}return false;}
 if(ui.finish>=0)return true;
 int id=ui.hit(x,y);
 if(id!=ui.hot){ui.hot=id;ui.hover=now();app.dirty=true;}
 if(m==WM_MOUSEWHEEL){nudge(id,GET_WHEEL_DELTA_WPARAM(a)>0?1:-1);return true;}
 bool moving=ui.held==Timeline||ui.held==Compass||(ui.held>=Scale&&ui.held<=PosY);
 if(m==WM_MOUSEMOVE&&moving&&(a&MK_LBUTTON)){drag(ui.held,x,y);return true;}
 if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){
  ui.focus=0;
  if(!id){
   if(ui.calMode||ui.edit){ui.calMode=ui.edit=0;app.dirty=true;}
   else if(ui.page==8||x<190||x>1250||y<78||y>732)ui.close();
   return true;
  }
  ui.held=id;SetCapture(h);app.dirty=true;
  if(id==Timeline||id==Compass||(id>=Scale&&id<=PosY))drag(id,x,y);
 }
 if(m==WM_LBUTTONUP){
  int old=ui.held;ui.held=0;ReleaseCapture();
  if(old&&old==id&&!moving)invoke(id);
  app.dirty=true;
 }
 return true;
}
}
bool uiMessage(HWND h,UINT m,WPARAM a,LPARAM b){return bell::message(h,m,a,b);}
