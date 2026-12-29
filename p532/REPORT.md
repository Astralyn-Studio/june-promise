# 光候归真 · v0.6.3.2-hotfix

从 fix/windows-desktop-compatibility 的 0a47869 继续，继承 436ee62 的桌面挂载和托盘回退。使用公开浦东参考点，私人位置文件不参与构建、录制或提交。

## 故障复现与修复

旧版在雷雨试映中打开 W，点自动后按 Esc，重新打开 W 仍为手动雷雨。面板原来会回滚临时试映编号。即使正常保存，原来的“自动”只清空编号，指定日期会挡住实况，模拟与网格共用 22 秒时间常数、积雪和玻璃水膜。新版本临时天气命令独立于设置事务。Esc 仍能撤销未保存的地点等设置。

“自动”退出试映日期并保持同步开关，“恢复实时”和 R 同时开启同步，离线启动例外。指定日期仅用天文光影或用户选择的模拟天气。按坐标读取有效缓存，网络节流不阻塞本地读盘。实况缺失、已过期或缓存回退时按需唤醒后台，保留 20 秒最小请求间隔。有效与获取时间都在 45 分钟内才可使用。缓存唯一写入端仍是解析成功的网络响应。

天气来源变化时分开保存出发帧与目标沉积量，旧水滴和水痕只读淡出。新粒子重置，终点清除旧层，重算光照及自动灯。快速重选以当前混合值开始。切入手动约 2 秒，退出约 4 秒，暂停时立即切换，隐藏时按既有节能策略停止绘制。普通同网格更新沿用 22 秒指数平滑。真实降水按目标重新积累，不重建试映期间的真实历史水滴。

太阳高度 −6° 到 −18° 之间平滑收低天空、云层和半球光。按室内灯光强度重算窗纱透光、净窗框、窗台、玻璃及雨滴反光。重新定位远楼窗口灯光。双后端共用窗景及织物颜色，保留正常白天和日出日落计算。

## 验证范围

- Debian 13、MinGW-w64、Wine 10、Xvfb。两个版本均运行实际 Windows EXE。新版通过 WinHTTP 从 Open-Meteo 取得上海 12 月 29 日 19:45 的网格，阴天、4.9°C、降水 0、能见度 15.7 km。雷雨为手动试映。自动后 Esc 再打开显示阴天，切换前后网格文件逐字节相同。旧版单独录制时为 20:00 网格、4.8°C、同为阴天无降水。两段录像采样相差约两分钟。网格估算有空间和时间偏差。
- [天气和桌面集成](evidence/integration.log) 用独立测试程序调用应用输入、后台缓存、渲染和挂载代码。模拟传输失败、有效缓存、节流期间更换地点、过期缓存及传输恢复。九种天气分别恢复干燥输入，测试时钟在 3.9 秒仍过渡，4 秒检查降水、能见度、水膜、粒子和积雪。每组再快速切换 27 次并检查暂停恢复。普通窗口及模拟 WorkerW 各跑 GDI、OpenGL llvmpipe，共 36 个恢复用例。另有 [桌面兼容](evidence/desktop.log) 和 [天文与天气回归](evidence/weather.log)。后者含 735840 组内部天文检查及从积雪恢复到有雨输入，未重新评估天文绝对精度。
- [像素对照](evidence/frames.csv) 为 1920×1080、上海 2027-02-14 晚到次日清晨、330°、模拟晴天、自动灯、示例板书 50 天。旧版与新版同条件。左窗取左上 365×650，天光取 x=215…279、y=280…349，Y 为 8 位 sRGB 加权值。中央 x=450…1699 全高 GDI 新旧像素一致，12 点白天整帧一致。新版六时段 GDI 与 GL 最大单通道差 2/255。另测 18:30 和午夜常开灯。
- Wine 和 Windows Server 的模拟窗口不能证明 Windows 10/11 Explorer、显卡驱动、多屏、唤醒或长时间稳定性。真实断网和重新入网仍需实机检查。[现场指南](../p5/WINDOWS.md)

## 复核

在仓库根目录依次运行 bash build.sh、bash pudong/check.sh、bash p531/build-test.sh、bash p532/test.sh。将 WeatherTest.exe 和 pudong/evidence/current.json 放在独立空目录，运行 WeatherTest.exe，支持分层 GL 时再加 --gl。每次用新的测试目录，程序生成本地夹具缓存。发行包排除测试程序。

截图脚本在隔离 Wine 环境运行，设置公开参考点、窗向 330°、自动灯，分辨率大于 1920×1080。把两个 EXE 分别放入 old 和 run 目录，旁边新建 art，依次运行 bash shots.sh old 和 bash shots.sh run。用 python3 compare.py art 检查。实际 EXE SHA-256 为 ce62819eb700de534f00e5933e8a78c1448e10c3dc57493907708fb72e1cf322。

## 发布回读

[GitHub Actions 52516617991](https://github.com/Astralyn-Studio/june-promise/actions/runs/52516617991) 从 aea0fba 构建。[Windows Server 2022 日志摘录](evidence/runner.log) 包括 GDI 窗口及模拟宿主的九种恢复、桌面回归、三个离线启动入口。软件设备 OpenGL 的证据仅来自 Wine。Windows 10/11 真机待验收。

[GitHub 预发布](https://github.com/Astralyn-Studio/june-promise/releases/tag/v0.6.3.2-hotfix) 的 ZIP 和 SHA256SUMS.txt 均已通过公开链接重新下载。[校验结果](evidence/download.log) 记录标签、目标、附件与摘要。公开 ZIP 为 21,850,490 字节，SHA-256 为 `25f44a67bd51423af4297b7afbd0f2de7ba92da896d9efa3accaabf48ee415dc`。本机打包与 Actions 的 ZIP 条目权限不同，解压的 19 个文件逐字节相同。断点为 7d8c0bc 的发行配置及本次报告。Gitee 标签一致，镜像任务缺少 GITEE_TOKEN，仅做读检查，未发附件。添加仓库 Actions Secret 后单独重跑 [mirror](https://github.com/Astralyn-Studio/june-promise/actions/runs/52516617991/job/162477088636)。

## Windows EXE 截图

[六时段同条件对照](evidence/six.jpg) · [蓝调与午夜](evidence/twilight.jpg) · [顶灯常开新旧对照](evidence/night.jpg)
