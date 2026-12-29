# P5.3.1 稳驻桌面 · Windows 挂载修复

用户在 Windows 10 教室设备复现了窗口预览正常、挂载后数秒返回的故障。旧版把不同失败合并成一条提示，现场的窗口树、系统构建号、显示布局与失败 API 未知。本轮修正能由代码和试验确认的问题，最终根因及实机修复效果需在原设备验收。

## 代码修复

- v0.6.3-preview 使用 GetParent 判断顶层 WorkerW，会将有所有者的弹出窗口误认为子窗口。改用 GA_ROOT，并在创建前后核验 Shell 进程、图标视图、实际父子关系和 Z 顺序。兼容返回图标 WorkerW 的桌面入口，只接受同进程 Progman。SysListView32 是否已创建只作记录。遍历候选直至找到有效背景，不再因第一个候选尺寸不符而放弃。
- 支持图标宿主下方的顶层 WorkerW、图标与背景同属一个父窗口的分层桌面，以及已验证位于图标 WorkerW 下方且没有图标视图的旧式 Progman。分层模式将自有子窗放在图标与背景之间。遇到无重定向位图的分层宿主，使用不带 CS_OWNDC 的独立分层窗口类。未知层级或次序不安全时返回预览。程序不隐藏或移动 Explorer 窗口，不创建顶层覆盖层，不更换系统壁纸文件。
- 先枚举，必要时分次向已验证的 Progman 发送 0x052C 布局请求，参数依次为 (0,0)、(13,0)、(13,1)，每种最多一次，每次超时 250 ms。请求完成后必须重新枚举。遇到明确拒绝访问即停止，不提权。该消息不属于稳定公开的宿主协议，不保证所有系统版本均支持。
- 显示器坐标映射到候选客户区，每条边仅容许两设备像素舍入差异。显示区域不足或实际子窗尺寸明显不符时拒绝。重新显示时使用实际客户区尺寸。保留 WS_DISABLED、WS_EX_NOACTIVATE、WS_EX_TRANSPARENT、HTTRANSPARENT 与 MA_NOACTIVATE。
- 托盘失败不再触发壁纸解绑，改为单独退避重试和最小化的控制窗口。再次打开 EXE 找回预览。冷启动时单实例锁早于窗口创建，恢复请求等待最多约五秒。Explorer 发出 TaskbarCreated 后重新注册托盘，仅在宿主失效时重挂。支持 D 菜单强制壁纸 GDI，分层宿主优先 GDI。初始化或提交失败保留兼容路径。
- 错误分为 D10–D14、D20–D23、D30–D34、D40–D41、D50。日志限定大小，在下次写入检查超过 256 KiB 时轮换。诊断脚本在临时目录生成本机报告，收集系统版本、桌面事件和最近一次可选采样，不读取学校位置、倒计时设置或天气缓存。详见[真机验收指南](../p5/WINDOWS.md)。

## 验证方法与限制

1. Debian 13，Node 24、sharp 0.35.5、MinGW-w64 POSIX。执行 bash build.sh、bash pudong/check.sh、bash p531/build-test.sh。测试程序单独编译，不随用户 ZIP 分发。使用自动化测试桌面运行 build/DesktopTest.exe，避免打扰教学。模拟宿主测试会创建临时窗口，使用替代的 Shell 入口及托盘返回值，不向真实 Explorer 发测试请求。
2. Wine 10 + Xvfb 1920×1080，实测模拟桌面缺失、缺少图标视图、三种请求、具有所有者的 WorkerW、跳过尺寸不符的候选、托盘失败与恢复、输入消息、错误 Z 顺序、负坐标矩形、允许 2 像素但拒绝 4 像素误差、下层 Progman、分层宿主、销毁重建、15 次重复挂载、GDI 及 OpenGL 请求、跨进程模拟宿主和 PID 校验。GL 设备为 llvmpipe 软件渲染。
3. 真实 Win10/11 的 WorkerW 与图标交互、切换投影仪、多屏 DPI、物理显卡、锁屏和睡眠、Explorer 重启、教学软件输入焦点及持续运行均待现场验收。模拟或 Server 结果不替代这些项目。发生异常时不尝试解除学校的限制，保留普通预览和原版运行目录。

## 发行核对

- [v0.6.3.1-hotfix](https://github.com/Astralyn-Studio/june-promise/releases/tag/v0.6.3.1-hotfix) 以预发布公开，目标 436ee62ea4ce2ed4831493870a8fd1ba37399fc8。[Actions 52511292569](https://github.com/Astralyn-Studio/june-promise/actions/runs/52511292569) 完成构建和校验。Windows Server 2022 通过独立的 Win32 模拟宿主测试及三个离线启动检测，实际记录为 GDI。参见[作业节选](evidence/windows-actions.txt)。Runner 有旧 Node Action 兼容警告，使用 Node 24 成功执行。
- 重新下载 ZIP 21839301 字节和 SHA256SUMS.txt 89 字节，公开 SHA-256 为 7d518d66ca398eec627e139fc1d5c21b7b37837a4d9a77e777b110f098193af2。19 个条目内容与本地包逐字节一致，中文名、CRC、内层清单与隐私检查通过。EXE SHA-256 为 06c9e19d8ee0e8aaa4b72988378e46e37c70ff622d5b32c0b5f539782b41f8fb。
- [天气、日期及太阳回归](evidence/regression.txt)通过，固定 2027-06-21 17:30，公开浦东参考点，330° 窗向，1920×1080 GDI 合成，晴天和大雨 BGRA 与 v0.6.3-preview [逐字节相同](evidence/comparison.txt)。专用位置配置单独离线验证，未进入公开包。
- [Wine 模拟层级](evidence/fixture.txt)与真实 EXE 分开验证。实际 EXE 通过 D 菜单重试后在 Wine 返回 [D10](evidence/fallback.txt)，可再次操作。一次测试中脚本等待 1 秒没定位到窗口，检查发现启动锁早于控制窗口创建。增加有界等待后，从 --wallpaper 启动约 0.65 秒再次打开 EXE，日志依次记录 second-launch 与 preview，第二进程退出码 2，第一进程可按 Q 退出。
- Gitee 已同步同一目标的 Git 标签。本次 Actions 没有获得 GITEE_TOKEN，镜像作业仅完成只读核对。回读 Gitee 发行列表只有 v0.6.3-preview，没有本次热修复。若补齐 [GitHub Actions Secret](https://github.com/Astralyn-Studio/june-promise/settings/secrets/actions/new)，仅重跑 [mirror 作业](https://github.com/Astralyn-Studio/june-promise/actions/runs/52511292569/job/162458880891)，不会重建程序或覆盖旧版。该热修复流程只补本标签。
- F11 在 1280×720 和 1920×1080 间往返。双击 Diagnostics.cmd 和 D 菜单导出均生成本机报告。两次自动脚本在记事本打开时未确认 Q 退出；改为关闭报告、重新定位预览窗口并确认焦点，再按 Q 后程序正常退出。请在预览窗口内使用快捷键。
