# Stage A.1 r3 · 已交付候审

当前断点在美术验收。仅验证日间画面。旧工程内部编号 A.2，对应本次总纲的 Stage A。现行阶段按 docs 中完整 20 章规范与用户最新授权解释。prior 下的历史文档只作追溯。

已完成旧版逐文件核验、两幅窗帘错峰响应、窗外与树影联动、局部消光、字形与上海日期、正片、审阅页、母版尺寸排版校样和测试。原始木门 PNG、旧 Blender 及早期 42、30 章原文件在本次挂载中缺失。现有素材未被重画替换。没有设置正式考试日期。后续范围见 TASKS.md。

## 恢复

在独立副本的工程根目录执行下列两条指令，可验证交付与十个分段。无需重新出图。

```sh
sha256sum -c SHA256SUMS
python tests/delivery.py
```

制片环境为 Linux，G++ 14、Node 24、ImageMagick、FFmpeg 含 libx264 和 drawtext、Noto Serif CJK、Python 3、NumPy。仅在需要重新渲染时执行下列步骤。先复制工作目录，避免改写历史报告。

```sh
python render-engine/run.py
cache/scene measure > tests/cloth.csv
bash render-engine/extra.sh
bash render-engine/proof.sh
bash render-engine/pages.sh
node tests/calendar.js
python tests/qa.py
python render-engine/manifest.py
python tests/delivery.py
```

run.py 重新编译缓存后可复用 cache/chunks 中匹配版本的 90 帧片段，未完成的临时段会重做。改动输入和渲染逻辑后自动按内容重新分段。PNG 元数据可能随时间变化，动态闭合比对解码像素。完整校验值针对下载时的原包。

审阅页回归需 Playwright 与 /usr/bin/chromium。将 mobile-preview 内容复制到本地 3000 端口静态服务的 a1 子目录，再运行 python tests/mobile.py。完成浏览器回归后重新运行 manifest.py。打包脚本 render-engine/pack.py 将归档写入上两级目录，另发版本前先更新版本名，已有同名 ZIP 会阻止覆盖。

回退 Stage A 时单独解压 June-Promise-Stage-A2.zip，按 checkpoints/01-audit.json 核对哈希。若只回看 A.1 的内部迭代，experiments/v1、v2 内保留对应的合成源码，覆盖至工作副本同名文件后可用 layers.sh 重出关键帧。正式继续前先确认用户意见，不自动执行 Stage B。
