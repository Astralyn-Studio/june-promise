 void conditions(){
  auto& cfg=app.weather;
  auto r=app.station.get();
  auto nowUTC=std::time(nullptr);
  bool enabled=!app.offline&&cfg.live;
  auto selected=meteo::select(app.trial,app.previewDate,enabled,r.sample,nowUTC);
  auto a=selected.sample;
  bool fresh=selected.channel==meteo::Grid;
  bool changing=app.scene&&app.scene->field.transition();
  auto source=app.trial?L"手动试映":app.previewDate?L"天文试映":!enabled?L"离线模式":
    fresh?(r.cached?L"有效缓存":L"实时网格估算"):r.state==1?L"正在同步":L"离线氛围";
  auto at=[](long long t){return t?format(L"%02d/%02d  ",cnDate(t)/100%100,cnDate(t)%100)+hm(cnMinute(t)):wstring(L"—");};
  int j=cfg.place==app.localPoint?0:1;
  while(j>=1&&j<5&&!(cfg.place==meteo::locations[j-1]))++j;
  const wchar_t* sites[]={L"本地",L"浦东新区",L"张江",L"川沙",L"惠南",L"自定义"};
  const wchar_t* names[]={L"自动",L"晴天",L"多云",L"阴天",L"大雨",L"降雪",L"雾天",L"雷雨",L"小雨",L"雨夹雪"};
  text(234,207,L"天气与风",28,s.ink,0,2,1);
  chip(201,1050,184,156,42,L"返回教室环境",false);
  rule(234,240,972);
  box(234,257,414,381,17,paper,.66);
  text(257,290,wstring(sites[j])+L"   /   "+source+(changing?L"   ·   过渡中":L""),18,s.accent,0,2);
  text(258,347,app.trial?names[app.trial]:fresh?(a.snow>0?(a.rain>0?L"雨夹雪":L"降雪"):a.rain>0?(a.storm?L"雷雨":L"降雨"):a.vis<1000?L"雾天":a.cloud>.82?L"阴天":a.cloud>.21?L"多云":L"晴天"):L"—",27,s.ink,0,2);
  bool data=fresh||app.trial;
  text(620,346,data?format(L"%.1f °C    %.1f m/s",a.temp,a.wind):L"无有效数据",19,s.ink,1);
  text(257,382,data?format(L"云量 %.0f%%   雨 %.1f mm/h   湿度 %.0f%%",100*a.cloud,a.rain,a.rh):L"保留本地天文光影",15,s.sub);
  if(data)text(257,404,format(L"能见度 %.1f km    阵风 %.1f m/s",a.vis/1000,a.gust),14,s.sub);
  rule(257,419,365);
  double km=r.sample.distanceKm(cfg.place);
  text(257,448,km<0?L"Open-Meteo   /   模式网格":format(L"Open-Meteo   /   距网格中心 %.1f km",km),15,s.ink);
  text(257,481,L"有效时刻   "+at(r.sample.valid),15,s.sub);
  text(257,514,L"最近获取   "+at(r.sample.fetched),15,s.sub);
  text(257,548,!enabled?L"同步已关闭":r.state==1?L"正在同步":r.state==3?
    (r.sample.fresh(nowUTC)?L"请求失败，保留有效缓存":L"请求失败，无有效数据"):
    !r.sample.fresh(nowUTC)?L"数据过期或尚未同步":r.cached?L"缓存   ·   网格估算":L"同步成功   ·   非站点观测",15,s.accent);
  chip(202,257,578,160,40,L"手动刷新",false);
  chip(203,432,578,190,40,L"恢复实时",true);
  text(681,276,L"天气同步",17,s.ink);toggle(204,1159,276,cfg.live&&!app.offline);
  segment(209,681,308,524,{L"本地",L"浦东新区",L"张江",L"川沙",L"惠南"},j);
  text(681,385,L"纬度",15,s.ink);input(214,738,363,167,format(L"%.5f",cfg.place.lat/1e5));
  text(937,385,L"经度",15,s.ink);input(215,995,363,210,format(L"%.5f",cfg.place.lon/1e5));
  text(681,438,L"天气试映",16,s.ink);text(1205,438,app.previewDate?L"选自动退出日期试映":!enabled?L"自动使用本地天文光影":L"自动恢复上海实时与天气",14,s.sub,1);
  for(int i=0;i<10;i++)chip(220+i,681+106*(i%5),459+43*(i/5),99,36,names[i],app.trial==i&&(i||!app.previewDate));
  text(681,568,L"风力",15,s.ink);
  segment(230,741,549,245,{L"微风",L"正常",L"强风"},cfg.power/50-1);
  text(1060,569,L"开窗",15,s.ink);toggle(233,1159,569,cfg.open);
  text(681,617,L"玻璃雨滴",15,s.ink);toggle(234,810,617,cfg.drops);
  text(980,617,L"低频闪电",15,s.ink);toggle(235,1159,617,cfg.flash);
  foot(L"上海时间   ·   WGS84   ·   同步时向 Open-Meteo 发送经纬度");
 }
