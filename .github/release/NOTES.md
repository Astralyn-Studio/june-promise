## 渲染革新 · Windows x64 预发布

下载 **JunePromise-P5-x64.zip**，用 PowerShell 执行 `Get-FileHash .\JunePromise-P5-x64.zip -Algorithm SHA256` 与 SHA256SUMS.txt 对照。完整解压后运行 JunePromise.exe。美术、字体与解码器已内嵌，支持离线启动，保留原版目录便于回退。

### 渲染与功耗

- 新增 OpenGL 分层合成。直射光、树影、材质细节、窗纱形变与粉笔字由着色器处理。CPU 仍负责天文、气象、几何与局部玻璃效果。修正全屏启动第一帧上沿缺失。
- GDI 兼容路径复用光场、减少全画面复制，保留原有投影和雨雪。自动模式识别软件设备时选 GDI。按 **D** 查看实际后端，选择自动、OpenGL 或 GDI，调整合成档、30/20/15 FPS 或低动效。支持屏幕关闭时暂停和恢复。
- 4K 为 3840×2160 分层合成，原画与光场为 1672×941。晴天动态投影仍会掉帧。教室建议先试 1080p，再按设备负载选择。

### 运行与验收

**S** 设置已确认的考试日期，未设置时保持净板。**T** 调整光照、窗向与时刻，**W** 查看 Open-Meteo 网格估算和模拟天气，**R** 恢复实时。断网时保留本地天文与倒计时。**D** 或托盘切换壁纸，找不到桌面宿主时退回普通窗口。**F11** 切换全屏，**Q** 或托盘退出。

发现黑屏或卡顿时先退出，运行 Fullscreen-GDI.cmd。退出所有实例后可用 Graphics-Check.cmd 本机诊断。未签名。回退请使用独立目录中的 [v0.6.2-preview](https://github.com/Astralyn-Studio/june-promise/releases/tag/v0.6.2-preview)。

### 测试范围

已执行 735,840 组太阳采样、9 种天气回归、三档分辨率画面对照、100 次后端和画质切换及失败回退测试。Wine 10、Mesa llvmpipe 为软件环境。未验证物理 GPU、Windows 10/11 图标层、Explorer 重启、睡眠、多屏与 24 小时连续运行。请先按 WINDOWS.md 在获准设备验收。

[画面对照与技术报告](https://github.com/Astralyn-Studio/june-promise/blob/dev/p5-render-performance/p53/REPORT.md)
