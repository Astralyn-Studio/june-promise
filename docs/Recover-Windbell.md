# 风铃 0.4.0 · 恢复和构建

Windows 用户使用运行包。工程师从 P3 源码包解压至空目录，根目录包含 `src`、`build.sh`、`assets/prebuilt/solar.jpf`、`windbell` 和测试。源码包提供实际数据，构建无需从网络拉取美术资源。首次恢复先在源码根目录运行下列命令。

```bash
sha256sum --check --quiet SHA256SUMS
bash build.sh
sha256sum portable/JunePromise.exe
bash tests/p3/core.sh
```

### 构建环境

本次使用 Linux x86_64、Bash、MinGW-w64 POSIX GCC / G++ 14、对应的 windres 和 objdump。参考 Debian 软件包为 g++-mingw-w64-x86-64-posix、binutils-mingw-w64-x86-64。自检另外需要原生 G++、libzstd 开发头和 Node.js。Windows 上运行无需安装这些组件。源程序静态链接 C++ 支持库，启动时直接读取内嵌背景、动画和图集。

- 运行资源 solar.jpf 应为 68,500,325 字节，SHA-256 为 `1b79d5b348d0803ac3854e0cbcc917d605e36dd9f70dfa472829d84116e121d8`。若从 Git 还原，先执行 `git lfs pull`，确认真实资源已经到位再编译。仅 P2 标签不包含 P3 的后续提交。
- `src/lighting.hpp`、`src/sun.hpp`、`src/core.hpp`、`src/parallel.hpp`、`src/scaler.hpp` 保留 P2 核心。图形和显示在 `glass.hpp` 和 `present.hpp`，界面在 `wind.hpp`，键鼠逻辑在 `input.hpp`，状态持久化和时钟在 `app.cpp`。
- 编辑文案或新增字形后，用 Node.js、Playwright、Chromium、Zstandard 命令行、Noto Sans / Serif CJK 与 Liberation 字体执行 `node windbell/atlas.cjs`，再运行 `bash build.sh`。默认 Chromium 位于 /usr/bin/chromium，可用 CHROMIUM 设置。普通构建直接使用随包提供的字形图集，无需浏览器。
- 原稿源文件在 `design/P3.1/`。图集脚本读取其中的独立插画、SVG 和字形，未将设置页截图当成可交互程序。不要丢失这些设计源文件。
- 更换母版时，在独立副本按 `bake.sh` 重做数据，再验证倒计时的定位。原 `docs/BUILD.md` 和 `docs/Report.md` 仅作 P2 历史记录，P3 以本页与 `docs/Validation.md` 为准。

### 如何复验

以测试专用 Wine 10 的 64 位前缀执行，确保不会改动日常配置。设置 WINEPREFIX、PATH，提供 wine64、wineserver64、Xvfb、xdotool、ImageMagick、FFmpeg。键鼠脚本必须运行在与其他桌面隔离的显示器，切换显示器前等待同一前缀中上一个 Wine 服务退出。运行前将测试包和原始输出另存。

1. `bash tests/p3/core.sh` 校验日期、缩放、光照与解码。
2. 在 1440 × 810 独立测试显示器上运行 `P3_FIXTURE=1 bash tests/p3/interact.sh`。该脚本使用预先存在的 P1 测试配置并检查其散列，要求无旧风铃配置。测试用考试日期与官方无关。
3. `bash tests/p3/bench.sh` 分别启动松散窗口和全屏性能采样。`bash tests/p3/screens.sh` 复核 4K 全屏面板并输出原图，P2_EXE 可选指向 P2 原程序。
4. 在干净的测试前缀用 `P3_FIXTURE=1 bash tests/p3/record.sh` 启动独立显示器并录制操作。录屏无音频，脚本使用真实鼠标键盘事件。另有 `node tests/p3/sheets.cjs` 将已有原图排成对照页。
5. Windows 实机使用 `portable/Windows-Check.ps1` 或在程序按 F8 采样。需单独验证学校设备显卡、DPI 与投屏。Wine 测量不能替代这一环节。

### 版本回退

本地开发分支为 `release/p3-windbell`。P3.1 设计确认提交为 `0ee1f9418ea30fc41890a70d63acdf1f116e5f87`，P2 基线为 `a8fc784d2f119fdf787ca0468c3f22e5a85fc739`。建议将独立源码包和本地版本记录一并保留。可直接把内容解压后继续编译，或在已有基线仓库中用增量 Git bundle 导入本地提交。导入时请在新分支操作。

```bash
git bundle verify /path/to/P3.bundle
git fetch /path/to/P3.bundle refs/heads/release/p3-windbell:refs/heads/recovered/windbell
git switch recovered/windbell
```

Git bundle 包含 P2 之后的版本差异，不包含 LFS 对象。独立源码包已经携带本次构建所需的真实 solar.jpf。要回到 P2，继续使用其原始发行包即可。两个版本的设置目录相互独立。

