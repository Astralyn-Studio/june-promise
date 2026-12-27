# 六月之约 · 光阴绘卷 0.5.0 预览

P4.3–P4.5 联合开发记录，分支 `dev/p4-pudong`。保留 P4.2a 底稿、P3 风铃设置中心、P2 太阳算法和独立中考倒计时。当前交付为原生 Windows x64 窗口及全屏应用，尚未接管桌面图标下的壁纸宿主。应用未签名，真机长测待做。

## 先看画面

[六种天气对照](screens/weather.jpg)　[晴](screens/1.jpg)　[多云](screens/2.jpg)　[阴](screens/3.jpg)　[雨](screens/4.jpg)　[雪](screens/5.jpg)　[雾](screens/6.jpg)　[雷雨](screens/7.jpg)　[小雨](screens/8.jpg)　[雨夹雪](screens/9.jpg)

上面是共用生产渲染代码的离线试映，上海时间 2027-06-21 16:00，窗向 260°，预热环境 6 秒。天气为合成输入，特意在夏天试映雪景以检查独立性。另见[黄昏](screens/dusk.jpg)和[夜雨](screens/late.jpg)。128 天为排版示例，请按 S 设置正式日期。

[真实请求后的 EXE](screens/online.jpg)　[同次教室](screens/actual.jpg)　[离线启动](screens/offline.jpg)　[手动恢复](screens/resumed.jpg)　[晴天试映](screens/panel.jpg)　[雨天试映](screens/trial.jpg)　[天文页](screens/solar.jpg)

这组来自 Wine 10 运行 Windows EXE 的虚拟显示屏。天气同步与时间试映可以单独切换。试映时上方气象参数取自预设，下方时间记录最近一次同步。按 W 打开天气页，选“恢复实时”同时恢复系统时间和联网查询。单独按 R 结束试映，保留开关设置。

## 气象与时间

- [地名响应节选](evidence/place.json)由 [Open-Meteo 地理编码](https://geocoding-api.open-meteo.com/v1/search?name=Pudong&count=10&language=zh&countryCode=CN)返回。中国上海市浦东新区，ID 1798524，Asia/Shanghai，31.23995°N、121.50094°E。附张江、川沙、惠南和手动经纬度。太阳按选定点计算，时间与倒计时均使用上海 UTC+8。自定义远离中国的坐标不自动切换时区，极昼极夜事件未验证。
- 气象采用 [Open-Meteo current](https://open-meteo.com/en/docs) 的模式估算。此次返回网格中心 31.247803°N、121.50000°E，离代表点约 0.88 km。这个距离无法推导网格精度，覆盖附近区域，不能代表整个浦东或住宅。仅向服务发送查询所需坐标和请求信息，不使用 Windows 定位。
- [和风天气](https://dev.qweather.com/docs/api/weather/weather-current/)提供中国本地城市及坐标查询，需开发者项目、授权凭证与 API Host。未申请、未付费、未实测，无法对两者的中国大陆可用性或准确率排名。当前选择免密钥、可返回多要素的 Open-Meteo 公共接口，适用于个人非商业验证。常规全天约 144 次请求，额外启动、重试和手动操作会增加用量。样本响应的限流窗口为每 60 秒 600 单位，本次成本为 1.1 单位。长期分发前复核[额度和许可](https://open-meteo.com/en/pricing)。
- 气象来源 [Weather data by Open-Meteo](https://open-meteo.com/)，地名来自 [GeoNames](https://www.geonames.org/)，遵循 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。工程摘录原始响应并对单位、时间和视觉强度进行转换。独立对照来源为 [NOAA Aviation Weather Center](https://aviationweather.gov/api/data/metar?ids=ZSPD&format=json)。
- 读取 current 的有效时间和 interval，记录本机获取时间，渲染使用系统 UTC 或用户指定的演示时刻。该接口无本站实测时间、发布时刻。样本为 900 秒区间，1.5 mm 折合区间平均 6 mm/h，雪深用 cm/h，混合降水分开处理。低温不会触发自动下雪。暂未接入分钟级降水预报。
- 后台 WinHTTP 线程在启动、恢复、手动操作时请求，成功后约 600 秒再取，失败后 30 秒递增至 600 秒，最短间隔 20 秒。按坐标独立缓存。有效时间和获取时间任一超过 45 分钟或超前超过 120 秒时弃用。失败时保留有效样本，失效后退回无降水环境和本地太阳。同步关闭时不再发起定时请求。配置与缓存位于 %LOCALAPPDATA%\JunePromise-Pudong，勿公开个人坐标或配置。

## 联网实测

以下按测试环境上海时间记录。测试时没有遇到现场降雨。

|时间|记录|结果|
|---|---|---|
|2026-12-28 01:40:08|[独立 HTTPS](evidence/current.json)|有效时刻 01:30，−0.5 °C，云量 0%，降水 0 mm，风 2.34 m/s|
|同一有效时刻 01:30|[浦东机场 METAR](evidence/zspd.json)|ZSPD，−1 °C，VRB01MPS，CAVOK，无显著天气。机场距查询点约 30.3 km，只能作区域对照|
|01:49:24|[WinHTTP](evidence/winhttp.txt)|有效时刻 01:45，−0.6 °C，零降水，风 2.27 m/s。获取时样本年龄 264 秒|
|01:52:32|[EXE 缓存](evidence/online.txt)|界面显示同一模式时次，01:52 获取。夜间无雨线，晴天未触发降雪|
|01:56:06|[切换后响应](evidence/resumed.txt)|从 --offline 启动，在 W 页点恢复实时，约 6 秒后的截图已显示同步成功，获取时间更新|

最后一次操作验证手动恢复。外网真实断线再接通、休眠唤醒、雨带抵达至画面响应的延迟和大陆家庭网络仍待验证。上述样本年龄并非天气事件延迟。系统另有轮询等待和缓动，普通天气参数约 22 秒走完差值的 63%，手动试映约 1.65 秒。降雨或降雪与实地的一致性尚无证据。

## 画面实现与限制

中性原画固定几何，黄昏与夜景用于推导低频照明增益。直射、树影、灯光、窗户、挂钟与板书各自更新。左窗使用补绘的无纱底片、纱帘透明度、风向及阵风惯性。按窗格裁切雨线、雾和雪，玻璃液滴可合并、滑落、折射并留下水痕。雨后湿润度随时间衰减。低频闪电默认关闭。积雪、远景反射、布料和叶片采用近似，细小边缘可能还有残影。右侧木门玻璃未独立做雨滴。

以 CPU 合成 1672×941 场景，环境光分片更新后交换缓冲，保留 OpenGL 展示和 GDI 兼容路径。4K 测试指显示输出，当前底图没有原生 4K 细节。动态系统无需历史 450 帧包。光影与天气直接参与渲染。

## 短测与恢复

Wine 10 x64、Xvfb、144 DPI、双 CPU 配额，强制 GDI，离线合成预设，2027 夏至 16 时。4K 为全屏，其余为客户区。原始 CSV 位于 [evidence](evidence/)。

|输出与场景|秒|平均 FPS|p95 帧间隔 ms|跳帧|峰值工作集 MiB|
|---|---:|---:|---:|---:|---:|
|1920×1080 晴|6.018|29.909|39.086|1|166.56|
|1920×1080 雨|6.021|30.060|41.745|0|166.55|
|1920×1080 雪|6.022|30.054|43.266|0|166.55|
|2560×1440 雨|6.025|29.876|46.108|1|172.95|
|3840×2160 雨|10.012|28.966|45.243|7|190.88|

4K 最长帧间隔 204.732 ms，尚有卡顿。未验证原生 Windows、GPU 帧率、24 小时稳定性或内存泄漏。可在显示页选 15 帧。关闭程序后在 Windows PowerShell 运行 `.\Windows-Check.ps1 -Seconds 300`，再加 `-GDI` 对照。运行 `.\Verify-Pudong.ps1` 独立检查默认位置、数据年龄和缓存时次。这两个脚本待 Windows 真机复验。

## 从源码恢复

Linux 环境建议 Node 24.22.3、sharp 0.35.5、MinGW-w64 GCC/G++ 14 POSIX、windres 和 objdump。原生检查使用 g++、libzstd-dev，出片使用带 libx264 的 FFmpeg，对照图需 Noto Sans CJK SC。已解压源码包时跳过前两行。

```bash
GIT_LFS_SKIP_SMUDGE=1 git clone --branch dev/p4-pudong https://github.com/Astralyn-Studio/june-promise.git
cd june-promise
npm install --no-save --no-package-lock sharp@0.35.5
bash build.sh
bash pudong/check.sh
bash pudong/show.sh
node pudong/contact.cjs
bash pudong/video.sh
```

生成 portable/JunePromise.exe。独立导出 Git 中 src、vendor、windbell、upstream/render-engine、pudong、build.sh 和 art/P4.2a/plates 下的 neutral、dusk、night 三张 PNG 后重建，与实测 EXE 逐字节相同。SHA-256 为 `56eb0a344ad55020ef7c9dfb0306f17f63b60294b6e7ade2a65bb79cd6c06996`。工具链版本差异可能改变哈希。P3 图集、字体、粉笔数据、窗景补绘均随源码保留。根目录旧版 SOURCE-SHA256SUMS、pack.py 和 bake.sh 为历史资料，当前版请使用本节命令。

检查通过 2027 年 1 至 6 月共 17,376 组时间朝向组合、9 个天气场景、上海午夜换日、过期拒收、降水换算、湿润衰减及部分窗框遮罩断言。这些断言检查程序行为，未标定真实气象误差。Wine 截图及测量脚本需专用 WINEPREFIX 和空闲的 P4_TEST_DISPLAY、wine64、Xvfb、xdotool、ImageMagick，请在独立工作副本中运行，会写入截图和 CSV。

build/media 输出四部无声视频。weather 为 20 秒晴转雨再放晴，sun 为 15 秒 04 至 22 时加速天文与天气联动，window 为 20 秒窗景裁切，mobile 为 35 秒拼接轻量版。使用真实太阳计算和模拟天气，切换速度经过加快。所有视频均已用 FFmpeg 完整解码检查。
