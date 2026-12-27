# 恢复和复核

单独解压 JunePromise-P4.2a.zip 可审阅全部新增原画和验证输出。进入 art/P4.2a 后执行 sha256sum -c SHA256SUMS。按 PROJECT_STATE.md 恢复状态。任务停在最终原画验收，未获确认前不要替换运行资源。

完整离线副本使用三个包。将 JunePromise-Windbell-0.4.0-Source.zip 解压到空目录，进入包含 build.sh 的根目录，依次合入 JunePromise-P4.1-Astra.zip 与 JunePromise-P4.2a.zip 中的 art 文件夹。保留两代 art 子目录及原 P3 源码和运行数据。构建风铃见 docs/Recover-Windbell.md。独立 ZIP 是源码与艺术文件快照，Git 分支历史保留在原本地仓库。无仓库时可以在恢复副本上重新初始化版本管理。

仅在恢复副本中复验，避免重写交付用 JPEG 和运行记录。Linux 需要 g++、libzstd、Node.js 和 sharp、Noto Serif CJK SC 字体。进入 art/P4.2a 执行 bash proof/test.sh ../..，或用第二参数指定真实 solar.jpf。P3 包中的该文件 SHA-256 为 1b79d5b348d0803ac3854e0cbcc917d605e36dd9f70dfa472829d84116e121d8。重排的 JPEG 与字体环境有关。继续制作前检查可用磁盘，建议在空间充足的位置解压和操作。
