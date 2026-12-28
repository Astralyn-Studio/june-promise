# 六月之约 · 风物与流光 v0.6.0 测试版

在 dev/p5-light-and-weather 续作。P4 基线 cfd45d5，P4 资产的桌面兼容版 026146b，视觉与程序构建 a5e4c27。正式发布前仍需 Windows 10/11 真机验收、4K 帧时间优化和原画细节复核。

[天气](evidence/p5/weather.jpg) · [昼夜](evidence/p5/hours.jpg) · [季相](evidence/p5/season.jpg) · [六处光照细节](evidence/p5/light.jpg) · [100% 裁切](evidence/p5/crops.jpg) · [P4/P5](evidence/p5/versions.jpg) · [联网窗口](evidence/p5/network.jpg)

## 运行

解压后运行 JunePromise.exe 或 Offline.cmd。按 D 打开桌面菜单，选择“设为桌面壁纸”，也可直接运行 Wallpaper.cmd。托盘菜单可返回预览、打开设置、暂停、选择显示器、切换填充、调整合成档位、启用登录启动或退出。低动效与电池节能将合成设为 1080p、最高 15 FPS。动态雨雪与水珠可以单独关闭。D 菜单设置立即写入 desktop.ini。主配置仍用旧格式，保存前沿用 .bak 备份。设置页按 Esc 撤销尚未保存的设置。

W 天气，T 试映，S 考试日，F11 全屏。试映只改变画面与挂钟。R 结束时间及天气试映，W 页“恢复实时”同时恢复联网。考试首日由使用者填写，未配置的 128 天仅示例。按上海自然日相减，考试当日及以后为零。程序运行不需要 Node、Wine 或素材目录。EXE 未签名。

## 源码与重建

Debian 13 x86-64，Node 24.22.3，sharp 0.35.5，MinGW-w64 GCC/G++ 14 POSIX、windres、objdump。检查需 g++、libzstd-dev，视频需带 libx264 的 FFmpeg，图表中文需 Noto Sans CJK SC。项目保留历史 LFS 指针，P5 构建不需要历史动画包。

```bash
GIT_LFS_SKIP_SMUDGE=1 git clone -b dev/p5-light-and-weather https://github.com/Astralyn-Studio/june-promise.git
cd june-promise
npm install --no-save --no-package-lock sharp@0.35.5
bash build.sh
bash pudong/check.sh
bash p5/stills.sh
node p5/compare.cjs
bash p5/movies.sh
```

解压源码包时从 npm 命令开始。build.sh 输出 portable/JunePromise.exe 和 build/imports.txt。pudong/check.sh 编译共享渲染器 build/proof。stills 输出 build/stills，compare 输出 build/compare，movies 输出 build/media。复现 P4/P5 对照时，在 cfd45d5 的独立检出中运行旧版 check.sh，将下述两张图复制到 P5 的 build/stills 再运行 compare。两个版本均用项目真实场景代码，输出尺寸不同，对照表按相同画幅缩排。

```bash
for i in 1 4; do
  build/proof "$i" 1 16 | ffmpeg -v error -f rawvideo -pix_fmt bgra -s 1672x941 -i - -frames:v 1 -pix_fmt rgb24 "p4-$i.png"
done
```

- src/app.cpp 负责配置、时间、渲染调度和单实例。src/desktop.hpp 与 desktop_menu.inc 管理宿主和托盘。src/wind.hpp、input.hpp、weather_panel.inc 继承风铃控制。
- src/sun.hpp、weather.hpp、sync.hpp 提供 UTC+8 太阳、WinHTTP、更新缓动和按位置缓存。src/room.hpp 与 lighting.hpp 提供投影几何。src/pudong.hpp、glazing.hpp、finish.hpp、present.hpp 分别承担环境光、窗景、输出细节和显示。[资产与许可](ASSETS.md)
- 从独立 git archive 导出的 a5e4c27 重新打包、编译和 cmp 验证成功。Windows EXE 的 SHA-256 为 `eb14d0842c437a68c4bbd3e867f443d170e5c3af149a9822a0540154c67a53a1`，4K 晴天 master.png 为 `f53afcb1f29e5f88ad97cee691ca6a856b8d6a3740ef4fbf14fdcda3d081f67e`。工具链变化可能改变二进制。P4 重建结果与原报告的 56eb0a34…6996 一致。

## 桌面边界与恢复

程序保留顶层控制窗接收任务栏、显示、电源及会话消息。GDI 子窗仅在核实 Progman、Shell 进程、图标 DefView / SysListView32 和 WorkerW 的层级、次序与目标屏幕矩形后显示。传统布局选图标宿主下方的 WorkerW，抬升式布局在 Progman 内将子窗置于 DefView 和背景 WorkerW 之间。未发现候选时向已识别的 Progman 发送有超时的内部 0x052c 请求并重新枚举。内部行为可能随系统更新变化。子窗禁用交互、拒绝激活，不写壁纸、不注入 Explorer。尝试至多四次，失败显示预览及标题提示。当前为单屏选择，指定屏丢失时采用主屏。

[合成窗口树测试](evidence/p5/synthetic.txt)在 Wine 独立进程运行。用本地窗口替代 Shell 入口，分别模拟两种布局，断言缺失图标列表时拒绝挂载、12 轮挂载/卸载、子窗父级、命中测试、图标丢失与宿主销毁。可在独立虚拟显示中执行下列命令。

```bash
x86_64-w64-mingw32-g++-posix -O2 -std=c++17 -DUNICODE -static p5/shell-fixture.cpp -o build/fixture.exe -lgdi32 -lopengl32 -lwtsapi32
cd build
wine64 fixture.exe
```

[实际 Wine Shell](evidence/p5/fallback.log)没有符合条件的桌面图标层。程序四次探测后返回预览。Wine 录屏展示 D 菜单、尝试挂载、回退、W/S/T。桌面挂载成功、真实图标交互、Explorer 重启、混合 DPI、锁屏、开机启动、异常退出后的桌面和多屏仍待 [Windows 实机测试](WINDOWS.md)。登录启动默认关闭。全屏覆盖暂停仅对壁纸生效，每秒检查一次。显示选择按系统设备名保留，系统重编号后需要复核。

## 天文、天气与美术

光线按左窗外法线、正北 0° 顺时针计算。程序继承默认 180°，视觉示例统一用 260°，太阳在窗背或地平线下时直射为零。代理窗格以太阳高度和方位反投到桌面、地面、黑板等接收面。云层、树影和纱帘调制直射，高光按 RGB 通道余量限制。环境光每次分片使用同一状态后整体交换，暗度高于 0.72 和低于 0.58 分别触发和解除天气补光，并按约 1.8 秒时间常数平滑。颜色计算保留原画显示空间近似，未做物理辐照度标定。

窗格遮罩分离雨幕与滴水，右侧窄通风扇开启时排除其玻璃水珠。近树、中景校园和山脊分别受雾影响。树冠颜色和新叶数随太阳赤纬连续变化。玻璃水滴合并、湿润和积雪取决于输入与经过时间。细树叶和窗框使用手工及颜色遮罩，运动中仍可能有边缘误差，右门玻璃只调光。[高分辨率重构范围](ASSETS.md)

[自动化检查](evidence/p5/check.txt)通过 2027 年上半年 181 天 × 24 小时 × 4 朝向以及 9 类天气，另测 260° 与反向、上海午夜、月末、当天及过期、闰年、过期与未来数据、雨雪换算、雨滴合并、通风扇遮挡、三档来回切换、重复帧和换字。太阳检查基于算法性质，未做观测站误差标定。

独立 HTTPS 响应与 Windows EXE 的 WinHTTP 请求均使用默认 31.23995°N、121.50094°E。测试环境上海时间 2026-12-28 19:53，界面收到 19:45 有效模式网格，3.2 °C、降水 0 mm、云量 0%、风 1.69 m/s。返回网格为 31.247803°N、121.5°E，间隔 900 秒。能见度按米，雨量与雪量按区间 mm 和 cm 折小时。缺失必要字段时拒收，沿用有效缓存。成功间隔 600 秒，失败从 30 秒退避至 600 秒，手动请求最短 20 秒。有效时间或获取时间过期 45 分钟后使用本地天文氛围。实地降雨同步延迟待测。[响应记录](evidence/p5/current.json) · [WinHTTP 画面](evidence/p5/network.jpg)

## 试映与性能

- 离线图默认为上海 2027-06-21 16:00、260°，预热 6 秒。雪和冬季为 1 月 15 日，春季为 3 月 15 日。雨后另模拟约 4.8 秒加速放晴。画面为模拟天气，使用正式渲染链和示例板书。检查过对照表，修正了山脊水平切线、书页木纹串色、旧纱帘残影与晴空误入阴雨场景。
- weather.mp4 为 24 秒模拟天气，切换时间常数 0.85 秒。window.mp4 为同段左窗特写，记录 60 次模拟水滴合并。solar.mp4 为 18 秒晴天 04–22 时，每秒一小时。shadows.mp4 为 10 秒 14–18 时投影近景。mobile.mp4 为 854×480、42 秒手机预览。上述均为 30 FPS 离线编码。wine-fallback.mp4 为 19 秒 15 FPS 实际 Wine 窗口录制。六段无声视频均通过 FFmpeg 完整解码。
- 下表是 Wine 10、Debian 13、Xeon Platinum 8370C、4 CPU 配额、16 GiB、Xvfb 3840×2160、96 DPI、GDI 真实 EXE 短测。全屏仅用于 4K。两版同参数，目标 30 FPS，离线天气，固定 2027-06-21 16:00，沿用默认 180°。P4 场景 1672×941，P5 自动档合成宽度与客户区匹配。CPU 为单核百分比，工作集按十帧采样。当前路径无 GPU 数据。测量期间使用外部截屏，最大间隔可能受影响。复测使用专用 WINEPREFIX 和 P5_TEST_DISPLAY 运行 bash p5/bench.sh。

|场景|P4 FPS|P5 时长 s|P5 FPS|p95 / 最大 ms|跳帧|CPU %|峰值 MiB|
|---|---:|---:|---:|---:|---:|---:|---:|
|1080p 晴|29.66|6.005|27.31|54.46 / 103.73|16|96.76|194.46|
|1080p 大雨|29.83|6.028|28.53|53.36 / 82.05|9|96.22|194.50|
|1080p 雪|29.69|6.000|28.83|46.39 / 94.17|7|94.16|194.47|
|1440p 大雨|29.31|6.018|27.42|48.69 / 158.66|15|107.84|216.81|
|2160p 大雨|28.80|10.017|17.87|92.16 / 497.93|114|106.22|276.34|

[P4 CSV](evidence/) · [P5 CSV 与截图](evidence/p5/)

4K 的 CPU 合成与显示开销仍大。已采用变化区域更新、缓存和双线程纱帘采样。30 FPS 目标未稳定达到。可以在 D 菜单选 1080p 或使用低动效。24 小时内存趋势、原生 GPU 帧时间、实机天气切换及耗电尚未验证。

同一环境追加 bash p5/bench.sh stress 的 1080p 试映。雷雨预设 10 m/s 风、18 m/s 阵风，60.001 秒，26.53 FPS，p95 58.22 ms，最大 202.14 ms，208 跳帧，CPU 97.73%，峰值 194.54 MiB。雪 60.026 秒，28.22 FPS，p95 45.58 ms，最大 181.84 ms，106 跳帧，CPU 94.49%，峰值 194.52 MiB。两者均在夏至固定时刻进行压力测试。冬季美术检查另用 1 月。[雷雨 CSV](evidence/p5/storm.csv) · [雪 CSV](evidence/p5/snow.csv)
