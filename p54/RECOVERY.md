# 极致画境 · 恢复说明

线上主开发分支 dev/p5-visual-remaster。美术、渲染接入、Windows 发行目标分别是 1ad67c4、c09ee65、042e44edaf80fe04912a9e1175ebaacf29aff6dd。标签 v0.6.4-preview 指向第三个提交。后续 2eea33b 只更新发行参数和中文说明。后续证据提交不改已发布程序。

## 取回工程

从 GitHub 下载时选开发分支。source.zip 为验证的发行目标导出。若使用 history.bundle 恢复，先验证再按需切换到发行点。

    GIT_LFS_SKIP_SMUDGE=1 git clone -b dev/p5-visual-remaster history.bundle june-promise
    cd june-promise
    git fsck --full
    git show -s --oneline v0.6.4-preview

若需完全复刻运行包，用 GIT_LFS_SKIP_SMUDGE=1 git switch --detach v0.6.4-preview，然后照 p54/REPORT.md 构建。完整 Git 备份含各 Git 引用可达对象，早期 LFS 大文件为指针，构建此版本无需下载。查看验证报告及后续开发时回到 dev/p5-visual-remaster。恢复时不要重新发布相同的标签。

## 继续制作

- 先修改 p54/illustration.cjs 对应图层，在 p54/paint.cjs 处理遮挡。按 p54/ASSETS.md 导出分层及遮罩。图层包的 proof PNG 是便于查看的缩小图。运行时的各档细节由 p5/master.cjs 单独生成。
- 复测天气与模拟宿主后，用 p54/capture.sh 保存新旧版 EXE 的原始画面，用 p54/gallery.py 和 p54/viewer.py 读取同一个含 art 目录的工作区。对齐检查基于 RGB，忽略 GDI 未用的 alpha 字节。p54/pairs.sh 在同一测试桌面交替采样。每次使用独立目录和公开测试点。
- 继续优化 4K 晴天时先看 .frames 中的 projection、glass、scale 及 present_chalk。下一步保留局部重绘成果，优先处理受光桌面与材质遮罩、日照更新开销、现场桌面挂载和图形驱动兼容。
- 不要提交个人位置文件、settings.ini、缓存、桌面诊断或令牌。个人 ZIP 与公共 ZIP 的 EXE 相同，个人位置数据不应上传。GitHub Actions 及 Gitee 镜像流程见 .github/release/README.md。

## 验收文件

frames.zip 含 49 张 EXE 原始画面转换的无损 PNG、汇总对照与双后端差异。compare.html 是从这些画面裁切并压缩的独立离线对照页。performance.zip 保留逐帧记录和汇总数据。verification.zip 含测试及下载校验记录。视频使用应用共享的离线合成器，关键信息见画面说明和 sequence.csv。
