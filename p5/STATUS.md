## P5 第一阶段

从 cfd45d5 建立独立分支。Node 24.22.3、sharp 0.35.5、MinGW GCC 14 POSIX 按原报告重建 P4，SHA-256 与报告一致。p5/evidence 根目录 CSV 是本轮 P4 Wine 10、96 DPI、GDI 实测。P4 画面不足包括阴天仍有蓝天、窗纱提取残影和低分辨率板书。

本提交可用 bash build.sh 恢复旧素材壁纸测试版。D 或托盘进入壁纸控制。desktop.log 记录宿主关系，Wine 未找到 Shell 图标层，四次重试后回退，见 compat.log。Windows 实机未测。原始 v0.5.0 可从 cfd45d5 独立构建。两版共用设置，另存 desktop.ini，原版可忽略。
