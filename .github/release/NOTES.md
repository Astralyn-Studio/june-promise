## 稳驻桌面 · Windows x64 预发布修复版

针对 v0.6.3-preview 在部分 Windows 10 电脑上预览正常、设为壁纸后数秒退回窗口的问题。原设备还需复测。目前没有证据把故障归结为单一原因。

### 如何更新

退出旧版并保留原目录。下载 **JunePromise-P5-x64.zip** 和 **SHA256SUMS.txt**，在 PowerShell 运行 `Get-FileHash .\JunePromise-P5-x64.zip -Algorithm SHA256` 核对摘要。完整解压到新目录，双击 JunePromise.exe，按 **D → 设为桌面壁纸**。无需管理员权限，不必关闭安全防护。沿用已有个人设置。未设置考试日期仍保持净板。

### 修复内容

- 区分具有所有者的顶层 WorkerW 与子窗口，遍历多个候选，核对 Explorer 进程、图标层次序与屏幕覆盖。改进分层桌面、显示缩放与 Explorer 恢复处理。
- 托盘失败独立重试，保留最小化任务栏入口。再次双击同一 EXE 可返回预览，按 Q 退出。登录启动默认关闭。
- 自动选择壁纸兼容路径，按 D 可勾选 **壁纸强制 GDI**。保留原有教室、天文、天气、光照、窗向和倒计时。

### 如果仍然回退

请记录标题栏 D 编号。按 **D → 导出桌面诊断（本机）** 或运行 **Diagnostics.cmd**，将记事本中的结果另存为 TXT。仅需反馈诊断结果、系统构建号及屏幕布局，请勿发送设置文件。若有管理策略限制，请联系设备管理员。

[真机验收及错误码](https://github.com/Astralyn-Studio/june-promise/blob/v0.6.3.1-hotfix/p5/WINDOWS.md) · [修复记录](https://github.com/Astralyn-Studio/june-promise/blob/fix/windows-desktop-compatibility/p531/REPORT.md) · [前一版本](https://github.com/Astralyn-Studio/june-promise/releases/tag/v0.6.3-preview)

### 验证边界

已在 Wine 和模拟 Win32 窗口中检查挂载、恢复、输入透明和诊断导出。晴天和大雨两组固定条件的 GDI 帧与旧版一致。模拟环境无法替代 Windows 10/11 真实 Explorer。原电脑的壁纸可见性、图标、任务栏、右键、课件焦点、多屏、睡眠及长期稳定性待验收。
