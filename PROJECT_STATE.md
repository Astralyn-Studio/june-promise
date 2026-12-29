# P5.5 · v0.6.5-preview · 轻盈守候

已发行 GitHub 预发布 116a1d4，回读 ZIP 与 SHA-256 通过。4 轮补测、原始数据和恢复说明见 p55/。Gitee 已同步源码标签，发行附件待授权。

# P5.5e · 轻盈守候

v0.6.5-preview 候选。22 组同场景输出一致，4K 晴天工作耗时下降约 14%，2K 大雨增加 6.7%，详见 p55/REPORT.md。

# P5.5d · 轻盈守候

F9 性能页、轻量资源采样、暂停恢复事件和 24 小时观察脚本已接入。

# P5.5c · 轻盈守候

按实际耗时、呈现间隔和输出环境选档，支持手动锁定、冷却、低内存保护。

# P5.5b · 轻盈守候

优化窗框、投影、板书、窗纱和 OpenGL 纹理上传。保留原始美术。

# P5.5a · 轻盈守候

以 2109f29 恢复，在 Wine 10 重测 042e44e 的发行 EXE。基线及后续验证见 p55/REPORT.md。

# 极致画境 v0.6.4-preview

已通过 GitHub Actions 预发布，目标 042e44e，配置 2eea33b。已下载并验证公开包。Gitee 源码及标签同步，发行附件待授权。

[开发报告](p54/REPORT.md) · [恢复工程](p54/RECOVERY.md) · [真机验收](p5/WINDOWS.md)

# P5.4c · 极致画境

v0.6.4-preview 构建检查点。新增 1080p 兼容档与相应回归，保留双后端。Wine 10 下已验证模拟桌面和天气恢复。详见 p54/REPORT.md。

# P5.4b · 极致画境

新母版下采样到 1672×941 光场，另按三档提取亮度细节。调整云层、降水、远景、窗灯反光、浮尘及材质响应。九种试映及午夜帧已渲染，735840 组天文样本、九种恢复和分块覆盖测试通过。

# P5.4a · 极致画境

从 df5f93d 继承 aea0fba，在 dev/p5-visual-remaster 保存旧版采集脚本和分层绘画。Wine 10 下旧版 GDI 4K 晴天 25.48 FPS，大雨 29.74 FPS，各 8 秒。见 p54/ASSETS.md。

# P5.3.2 光候归真

预发布 v0.6.3.2-hotfix 对应 aea0fba，发行配置 7d8c0bc。已从 GitHub 下载并核对附件。Gitee 同步标签，待授权补发行。

从 fix/windows-desktop-compatibility 继续。天气来源和过渡在 src/weather.hpp，按键和面板见 src/input.hpp、src/wind.hpp，玻璃与夜景见 src/glazing.hpp、src/room.hpp。阅读 [报告](p532/REPORT.md) 和 [验收指南](p5/WINDOWS.md)。桌面修复保持，后续请在受权的 Windows 10/11 设备完成验收。

# P5.3.1 稳驻桌面 · 热修复断点

GitHub 已预发布 v0.6.3.1-hotfix，标签 436ee62，发行配置 e310c04。Windows Server 模拟宿主、离线启动及远程下载核对通过。Gitee 已同步标签，发布作业待密钥。

从 dev/p5-render-performance 的 44a531e 分出 fix/windows-desktop-compatibility。保留 v0.6.3-preview 和全部旧分支。先读 [修复报告](p531/REPORT.md) 与 [Windows 现场验收](p5/WINDOWS.md)。挂载逻辑见 src/desktop.hpp、src/desktop_menu.inc，恢复与电源消息见 src/app.cpp。若继续遇到问题，先取得 D 编号和用户同意分享的诊断报告，不能根据 Wine 的布局推断教室电脑根因。

# P5.3 · 发行断点

开发分支 dev/p5-render-performance。v0.6.3-preview 指向 550b371，发行配置在 9a4b353，GitHub 已发布并回读。先读 [实测与限制](p53/REPORT.md) 和 [验收表](p5/WINDOWS.md)。恢复时从开发分支继续，保留原有位置文件，勿提交私人配置。Gitee 等待仓库 Actions Secret 授权，见[镜像恢复](p53/MIRROR.md)。下一步需用获准的 Windows 10/11 设备测实际 GPU、桌面和 24 小时稳定性。

# P5.3 渲染革新

3e98738 包含全屏修复。发布构建从 build.sh 生成。验收截图、运行和桌面回退日志见 p53/evidence，自动发行请查看 p53/MIRROR.md。
Windows runner 离线启动检查与只读优先的双平台补发见 [发行说明](p53/MIRROR.md)。
已修正全屏首帧的 GL 顶部黑边。完整帧、4K 局部裁切和画质切换结果见 [画面验证](p53/REPORT.md)。
已构建 Windows x64 候选版。新增 WGL 双阶段投影和材质合成、GDI 局部重用、D 菜单后端和帧率控制、关屏暂停及离线诊断。735,840 组太阳采样和 9 种天气回归通过。恢复时沿用该分支，先读 p53/REPORT.md 与 p5/WINDOWS.md。

从 eb79082 分出 dev/p5-render-performance。先读 [计时说明](p53/REPORT.md)。发版配置提交含 [preview] 才会在此分支推送时启动发行。

# P5.2 光落窗前 · v0.6.2-preview

继承 a968685，c677074 为画面与分层样件。候选版继续修复了窗扇蓝边，按横带并行重采样并复核局部刷新。工作流中的 TARGET 决定发行标签，后续从 dev/p5-light-and-weather 的最新有效提交恢复。见 [P5.2 报告](p52/REPORT.md) 和 [分层记录](p52/ASSETS.md)。恢复时保留原有安装目录和本机位置文件，核对发行工作流及目标提交，测试通过后再发布。

v0.6.2-preview 已发布，标签目标 8dd1aab，发行配置 6981c18。Actions 上传及独立下载校验成功。草稿预建方法见 [.github/release/README.md](.github/release/README.md)。下一轮先核对远端提交和标签，保留本机位置文件与上次运行包。优先实测原生 Windows 桌面与 24 小时运行，然后优化晴天动态投影。请勿用本次 Wine 的窗口回退代替图标层验收。

# P5.1 与现实同频 · v0.6.1-preview

从 dev/p5-light-and-weather 恢复，上一发行基线 ce1173b，自动化发行基线 0282b6f。使用 Node 24.22.3、sharp 0.35.5、MinGW-w64 POSIX、g++ 和 libzstd，运行 bash build.sh 与 bash pudong/check.sh。新验证入口与结果见 [P5.1 记录](p51/REPORT.md)。

公开版以浦东代表点为初始位置。个人配置只在本机保存。换电脑时另行保管 location.local.ini。切勿提交该文件、设置、原始天气响应、私人实拍或带个人地点的测试图。下一轮先读远端分支与发行标签，再核对 [Windows 验收表](p5/WINDOWS.md)。

8a971ec 为功能里程碑。后续候选版加入按光照变化失效的投影缓存、桌面恢复重绘、离线请求保护和内存观察。版本标签目标以 .github/release/preview.env 的 TARGET 为准。
