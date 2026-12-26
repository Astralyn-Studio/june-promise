# 六月之约 · 上海太阳环境 P2  |  0.3.0

双击 portable/JunePromise.exe，默认进入上海实时。试映按 1、2、3，按 R 回到今天。T 改左窗朝向和顶灯，F7 看天文时刻，S 设中考首日，F11 全屏。完整帮助在 portable/使用说明.txt。Windows x64 便携程序含全部运行资源，不需要安装素材、字体或联网。未签名。

## 看片

- preview/Compare.mp4 同时对照元旦和夏至，数字为上海时刻和太阳几何高度角。
- preview/20270101.mp4、20270621.mp4 是各自全幅画面。30 秒横跨一天，在黎明和黄昏放慢。窗帘继续按原速摆动。试映用 128 天示例。
- preview/Shanghai.jpg 对照上半年每月 21 日的 18:10。tests/ui 和 tests/save 为程序实拍。docs/Report.md 记录测量边界及依据。

## 恢复工程

解压工程包，进入 JunePromise-Solar-P2-Project 目录，在 Linux 执行 sha256sum -c SHA256SUMS。日常运行只需 portable 整个目录。沿用本机用户设置时请另行保留使用说明列出的 ini 文件。随包 tests/save 是虚拟环境测试样本，与实际考试安排无关。

- 当前源代码在 src。build/solar.jpf 是已校验的分层资源。vendor 是静态解码器。upstream 保存 A.1 原始素材与引擎子集，其中的文档和 SHA256SUMS 是历史资料，完整性以根目录清单为准。
- 用 Linux 的 Bash、MinGW-w64 POSIX 交叉编译器和 binutils 运行 bash build.sh 即可编译。不需要旧版工程、网络或重新生成原画。请在解压副本构建以保留发布文件。
- 需要重制资源时运行 bash bake.sh 后再运行 bash build.sh。需本机 g++、libzstd-dev、ImageMagick 6 和 Node.js。bake.sh 在 build/input 中复制上游代码，记录薄纱覆盖率，完整写入后才替换资源。字体已嵌入，换界面文字才需按 tests/font.py 安装字体及 fontTools 后重制。
- 复验天文计算用 g++ -O2 -std=c++17 tests/solar.cpp -o build/check，执行 build/check > build/measure.csv，再以安装 ephem 4.2 的 Python 运行 tests/validate.py。参考数据在 tests/usno。数值测试只在开发时需要这些工具。
- 用 bash tests/demo.sh、bash tests/compare.sh 和 bash tests/months.sh 复现影片和对照图。需 FFmpeg 含 libass、libx264，Python 3、ImageMagick、Noto CJK 字库及 fontconfig。tests/parity.sh 对比并行前后。Wine 测试脚本仅适用于隔离测试前缀和虚拟 X 显示器。
- 早期 P2 遮罩及画面在 history/r1、r2，并行调整前源文件在 r3。历史发行包保留在项目外，history 中附原始发行包散列。pack.py 在父目录的上一级生成两个包，若同名归档存在会停止，避免覆盖。
