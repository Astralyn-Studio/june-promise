# P3.1 续作记录

**当前停在视觉选择。** 先打开 `gallery.html`，从 A 晴窗、B 风铃、C 星轨中选择主方向。设计建议为 B。未进入 P3.2 设计系统或 Windows 实现。不要重建已验收的教室与 P2 程序。

## 基线和工程范围

- `BRIEF.zh.md` 保存了原附件，核对第 01 至 28 章连续，结尾为“现在开始执行。”。
- [源仓库](https://github.com/Astralyn-Studio/june-promise) 的稳定基线为 `v0.3.0-solar-p2`，提交 `a8fc784d2f119fdf787ca0468c3f22e5a85fc739`。本地设计分支 `design/p3.1-glass` 从此提交分出，变更限定在 `design/P3.1/`。本轮没有推送、发布或移动稳定标签。
- 本地断点依次为 `0b846de` 底图、数据及品牌，`fa806f3` 三套画板，`604e484` 轨迹与布局复核，`018229d` 设计稿、手机对比图及画廊。附件 ZIP 包含当前 P3.1 设计目录的完整文件，P2 稳定基线与原 Windows 发行包单独保留。
- 原工作区 P2 的 SHA256SUMS 共 196 项均匹配。Stage A、A.1、P1 工程和运行包、P2 工程和运行包共六份历史归档复核通过。旧工程、已有素材和归档均保留。

## 产物与检查

| 文件 | 用途 |
|---|---|
| `gallery.html` | 完整解压后离线看稿，可切换方案、页面、查看或下载原图 |
| `review/{A,B,C}-*.jpg` | 每套日间、黄昏、夜间、倒计时、教室环境、右键菜单各一张，共 18 张 3840 × 2160 |
| `review/phone*.jpg` | 4 张 1080 × 2255 竖版对比图，适合手机直接查看 |
| `assets/` | 3 张 P2 教室时段底图、1 张三时段校园插画、3 枚独立 SVG 标识及天文数据 |
| `index.html`、`identity.js`、`src/` | 可编辑的单页设计稿、 SVG 路径、布局、图表及采样器 |
| `render.cjs`、`sheets.cjs`、`verify.cjs`、`sample.sh` | 导出、手机对比图、画廊验证与可选采样工具 |
| `SHA256SUMS` | 设计目录内除清单自身外各文件的 SHA-256 |

- 本次检查全部 18 个画板的控件横向溢出，检测列表均为空。复看后调整了 B 的夜间标记、A 和 C 操作区底边距、黑板裁切、滑轨对齐、罗盘配色、菜单位置及黄昏对比度。
- `verify.cjs` 用本地文件模拟静态站点，无外部网络请求。Chromium 在宽 1440 和 390 CSS 像素下均通过 18 个路径、原图解码尺寸、原图与保存链接、方向键循环和页面宽度检查。上海数据 1,441 点的范围及日出日落阈值交叉检查通过。未做真实手机、Windows 应用或动画性能验证。
- 画板用 1440 × 810 逻辑布局和 8/3 输出倍率，原始背景尺寸独立记录于 README。精确审稿以导出的 JPEG 为准，浏览器本地字体可能影响源稿实时排版。

## 恢复与再导出

只看或编辑当前设计，无需再下载 P2。将压缩包解到新目录，进入包含本文件的目录，运行 `sha256sum -c SHA256SUMS` 核对文件。浏览器打开 `index.html?view=B-eve` 查看单页源稿，可将参数改为任意原图文件名去掉扩展名。完整评审只需打开 `gallery.html`。

若从独立 Git 环境续作，先检出上面的 P2 稳定标签，启用 Git LFS 并拉取资产，在新分支中把压缩包内的设计文件夹放到 `design/P3.1/`。保留 P2 的原始目录结构。当前工作区可直接使用已有设计分支。

本次使用 Node.js 24.22.3、Playwright 1.62.1、Chromium 156.0.8078.79、Noto Sans CJK SC、Noto Serif CJK SC、Liberation Sans 和 Liberation Serif。请在副本运行下面的命令，避免重新生成的图覆盖验收稿。Chromium 路径默认是 `/usr/bin/chromium`，可用环境变量 `CHROMIUM` 指定本机路径。脚本仅用于可信的本地设计文件。

```sh
npm install --no-save --no-package-lock playwright@1.62.1
node render.cjs
node sheets.cjs
node verify.cjs
```

已有底图和天文采样随包保存。只有在主动核对基线时，才需要 G++、FFmpeg、Zstandard 开发库及完整 P2 目录，并在设计副本执行 `bash sample.sh /path/to/solar-p2`。该脚本会重新导出三个时段和采样数据。请先确认 `build/solar.jpf` 或 `assets/prebuilt/solar.jpf` 是实际的 P2 文件。

## 下一个断点

等用户确认主方向与希望保留的细节。随后才进入 P3.2，优先验证真实背景上不同尺寸的文字对比、玻璃取样开销和焦点顺序。P3.1 的试映标签、导航、日期选择、保存和开关均为静态构图，任何应用功能需在后续实机验证后再记录通过。

