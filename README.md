# 六月之约 · Solar P2

日式手绘教室随上海真实太阳位置连续变化。P2 保留 A.1 的原画、局部动画和粉笔字，离线显示中考倒计时。当前版本为 `v0.3.0-solar-p2`，默认采用南向窗。画面以 1672 × 941 原画为基础并适配 4K 屏。

Windows x64 用户可从 [版本发布页](https://github.com/Astralyn-Studio/june-promise/releases/tag/v0.3.0-solar-p2) 获取便携包，完整解压后双击 `JunePromise.exe`。按 1、2、3 试映，R 恢复上海实时，T 调整窗向和灯光，F7 查看天文数据，S 设中考首日，F11 切换全屏。详见[使用说明](portable/使用说明.txt)。

| 路径 | 内容 |
|---|---|
| `src/`、`vendor/` | P2 Windows 源码、嵌入字体与解码器 |
| `upstream/`、`assets/prebuilt/` | A.1 上游资源及 P2、P1 构建所需的预烘焙资源 |
| `heritage/` | A.1 原画与渲染器、P1 源码和运行程序、原历史归档校验清单 |
| `preview/`、`tests/`、`docs/` | 动态演示、天文对照、性能记录和工程文档 |

开发与恢复见[构建说明](docs/BUILD.md)。版本历史见[变更记录](CHANGELOG.md)。美术和测量边界见[验证报告](docs/Report.md)。
