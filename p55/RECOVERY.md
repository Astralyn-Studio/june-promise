# P5.5 恢复与复测

开发分支 dev/p5-adaptive-performance，发行目标由 v0.6.5-preview 精确标记。后续提交只记录触发参数、证据与恢复信息。历史版本使用原标签，不做强推。完整 Git 历史备份可用 git bundle verify 在已有仓库核验，或在新目录执行以下命令。

```sh
GIT_LFS_SKIP_SMUDGE=1 git clone -b dev/p5-adaptive-performance history.bundle june-promise
cd june-promise
git checkout --detach v0.6.5-preview
npm install --no-save --no-package-lock sharp@0.35.5
bash build.sh
bash pudong/check.sh --reuse-asset
g++ -std=c++17 p55/governor.cpp -o build/governor
build/governor
bash p531/build-test.sh
bash p532/test.sh
bash p55/build-standby.sh
```

使用 Debian trixie、Node 24.22.3、MinGW-w64 x64 POSIX、G++、libzstd-dev。源码 ZIP 解压后跳过 Git 命令即可。构建只读仓库内美术和 windbell/atlas.bin，不需要历史 LFS 大对象、私人文件或浏览器。p55/glyphs.py 是维护时扩展中文字形的可选脚本，须有 Python Pillow、zstd、Noto CJK。完整历史指 Git 提交与指针，旧版独立 LFS 实体如需恢复另取。保留 P5.4 的 [分层说明](../p54/ASSETS.md)。

- 便携程序在 portable/JunePromise.exe。将两个版本分别置于隔离测试目录 old 和 new，旁边建立 perf 和 art。以 3840×2160、96 DPI 的一次性 Wine 前缀使用公开代表点及 330°、无遮挡、30 FPS。不要将私人位置文件放入测试目录。运行 p55/bench.sh base、pairs、extra 及 p55/capture.sh old all、new all。路径从测试目录计算，先设置 wine64 的 PATH。p55/pairs.py 与 p55/report.py 接收 perf 路径。
- 在隔离目录放置 DesktopTest.exe、WeatherTest.exe、StandbyTest.exe 和 pudong/evidence/current.json。前两者为继承的 Win32 模拟，WeatherTest.exe --gl 用于支持兼容上下文的环境。第三个只模拟前台覆盖和电源标志，使用真正的 App::run 和 Win32 定时器，需单屏、普通账户和默认桌面设置。不得把测试程序装入发行包。
- 可选的 p55/fixture.py 在 build 生成单独的演示翻译单元。按 build.sh 的链接参数用 -Isrc build/fixture.cpp 替换 src/app.cpp，输出到隔离目录。F2 注入慢帧，F3 注入余量，每个场景帧推进十个控制器样本，面板和动画按实际时间运行。此程序只用来演示，不能用来跑分。普通发行程序没有注入热键。
- 下一轮优先在 Win10/11 现场核验显卡、课件覆盖、混合 DPI、资源曲线与 4K 尾部卡顿。仅在环境授权时运行长测，遇到策略限制请停止。恢复步骤见 [现场验收](../p5/WINDOWS.md)。
