《六月之约》P5「风物与流光」Windows x64 预发布版。基于 `dev/p5-light-and-weather` 的 `ce1173b` 构建。

## 本次更新

- **画质与光照**。新增 3840×2160 分层重构、1080p 和 1440p 合成档位。细化桌椅木纹、窗框和黑板粉尘，加入独立窗纱、枝叶和粉笔板书。太阳投影、云影、室内灯光和季相随时间变化。
- **浦东天气**。沿用约十分钟同步和离线缓存。增强远景雾化、玻璃水滴汇流、降雨遮挡和雨后湿润效果。支持模拟天气试映。
- **动态壁纸**。新增桌面挂载、托盘控制、暂停与恢复、显示器选择、登录启动和低功耗设置。未找到兼容桌面宿主时自动返回预览窗口。

## 下载与运行

下载附件 `JunePromise-P5-x64.zip` 并完整解压。运行 `JunePromise.exe` 打开预览，按 **D** 选择“设为桌面壁纸”，也可直接运行 `Wallpaper.cmd`。教室美术资源内置于 EXE。离线启动使用 `Offline.cmd`。

**W** 打开天气，**T** 调整光影，**S** 设置考试日期，**R** 返回实时，**F11** 切换全屏。未配置考试日期时显示的 128 天为排版示例。

可在 PowerShell 中运行 `Get-FileHash .\JunePromise-P5-x64.zip -Algorithm SHA256`，与附件 `SHA256SUMS.txt` 核对。

## 测试与已知问题

- 构建结果已与独立重建的 EXE 逐字节核对。Wine 10 下验证了预览、离线启动、天气联网和壁纸挂载失败后的回退。Windows 10/11 原生桌面挂载、Explorer 重启、多屏与休眠恢复仍待真机测试。
- Wine 10 的 GDI 短测中，大雨场景在 1080p、1440p 和 4K 分别约为 28.53、27.42 和 17.87 FPS。部分原画、基础光场和天气粒子使用较低分辨率素材。24 小时稳定性待验证。
- EXE 尚未进行 Authenticode 签名。

[开发报告](https://github.com/Astralyn-Studio/june-promise/blob/ce1173bdbd3fdd28b4613a1a88ac2f4300396e8d/p5/REPORT.md) · [Windows 真机验收指南](https://github.com/Astralyn-Studio/june-promise/blob/ce1173bdbd3fdd28b4613a1a88ac2f4300396e8d/p5/WINDOWS.md)
