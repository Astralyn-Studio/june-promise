# 断点与恢复

当前停在 P4.1。先阅读 PROJECT_STATE.md、ART_DIRECTION.md、QUALITY_REPORT.md，确认用户选定方向后再开启 P4.2。不要把有板书的静帧直接覆盖运行资产。

## 离线恢复

1. 将 JunePromise-P4.1-Astra.zip 解压到新的目录。打开 art/P4.1/gallery.html，或直接看 review 和 paintings。只看画不需其他文件。
2. 同时保存 JunePromise-Windbell-0.4.0-Source.zip，SHA-256 为 d957cdcd22f29c5de26c3d1e8f51f2efbaf9f0bda5e66f85fc6a4f454e8fb6c4。解压至空目录，进入 JunePromise-Windbell-0.4.0。检查 SHA256SUMS 后将第一包中的 art 目录复制到该源码根目录。得到构建所需的 P3 源码、实物 solar.jpf、风铃素材及全部 P4.1 新工作。P3 构建方法见 docs/Recover-Windbell.md。原程序不会自动切换为新画。
3. 在 art/P4.1 内执行 sha256sum -c SHA256SUMS。若需要重做排版，请在副本中执行 node sheets.cjs。不同字体或编码器可能改变 JPEG 的哈希。
4. 原 Git 历史恢复为可选操作。P4.1.bundle 只含从 P3 到当前评审的增量，要求已有 6489ee52a4894d0cfacd13b5839e8b3773814127，不含 LFS 内容。已有该提交时可在干净仓库执行以下命令，使用新的空路径。

```bash
git bundle verify /path/to/P4.1.bundle
git fetch /path/to/P4.1.bundle refs/heads/art/p4.1-astra:refs/heads/recovered/astra-p41
git worktree add ../astra-review recovered/astra-p41
```

若仅有 P2 仓库，先按风铃恢复文档导入 P3.bundle。若没有旧仓库，直接采用上述两包离线恢复即可。版本汇总见 CHANGELOG.md。
