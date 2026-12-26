# 六月之约 · Windows P1

用户已通过 A.1 视觉验收。当前为原生窗口与前台全屏展示技术验证。请阅读 [使用说明](portable/使用说明.txt)、[实测报告](docs/Report.md)、[架构说明](docs/Engineering.md)。实际运行录屏在 tests/proof/Running.mp4。

## 断点

保留旧版画稿、独立分支源码、字形、制片器及打包前的无损动态素材。上游回退归档 June-Promise-Stage-A1-r3.zip 的 SHA-256 为 9cde3f79224256d3276324611122def0334eb2c049bb51489702162495dc06d4。无需旧归档也可以重建本版。

请先在解压根目录执行 sha256sum -c SHA256SUMS，再另存工作副本。Linux Debian 13，GCC 14、MinGW-w64 x86_64 posix GCC/G++、binutils-mingw-w64 与 Bash 可交叉编译。Windows EXE 不要求用户安装这些工具。

```sh
bash build.sh
sha256sum -c tests/release.sha256
```

编译器版本不同可能导致产物哈希不同。build.sh 使用已有 build/day.jpf。若要从上游画稿重新生成该文件，安装 Node、ImageMagick、g++、libzstd-dev 后运行 bash bake.sh，再运行 bash build.sh。bake.sh 在 build/input 中工作，不写入上游。不要在旧发布目录内手动替换上游同名文件。检查字体仅在修改文字时需要 FontTools、Noto Sans CJK 与 tests/font.py。Zstandard 1.5.7 单文件解码器及授权保存在 vendor 及 portable。上游的旧打包脚本仅供查阅。

## 回归

```sh
node tests/calendar.js
g++ -O2 -std=c++17 tests/core.cpp -o build/core
node tests/reference.js | build/core
g++ -O3 -std=c++17 tests/scaler.cpp -o build/scale
build/scale
# 完整重新烘焙后可运行
bash tests/roundtrip.sh
```

tests/scripts 是 Linux 测试脚本样本，假设配置独立 Wine 前缀和虚拟显示器，依赖 wine64、xdotool、xwininfo、ImageMagick。只在隔离显示器和工作副本中重跑。优先使用原生 Windows 实机复验。Windows 端可以用 F8 或在可写目录执行 JunePromise.exe --fullscreen --bench=60，按需附加 --gdi。命令行采样正常结束写入当前目录 metrics.csv 并自动退出。输出仅为本机 CSV。可选 PowerShell 脚本尚未经 Windows 验证。
