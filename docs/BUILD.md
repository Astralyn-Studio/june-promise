# 检出、校验和恢复

在 Linux 安装 Git LFS、Bash、MinGW-w64 POSIX 交叉编译器与 binutils。Debian 系可安装 `git git-lfs g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64`。参考发布使用的具体编译器版本见本页末尾。

```sh
git clone https://github.com/Astralyn-Studio/june-promise.git
cd june-promise
git checkout v0.3.0-solar-p2
git lfs pull
git lfs fsck
sha256sum -c SOURCE-SHA256SUMS
mkdir -p build
cp assets/prebuilt/solar.jpf build/solar.jpf
bash build.sh
```

产物为 `portable/JunePromise.exe`。同一工具链可用 `sha256sum -c tests/release.sha256` 比对发布版。不同版本的编译器可能生成不同的 EXE 散列。原有 P2 重制流程见 [P2 工程记录](P2-original.md)，需额外安装本机 g++、libzstd-dev、ImageMagick 和 Node.js。影片与历史 EXE 通过 Git LFS 获取，GitHub 自动生成的源码 ZIP 可能只包含指针。

恢复 P1 时将 `heritage/Windows-P1` 复制到独立目录，创建其中的 `build/`，将 `assets/prebuilt/day.jpf` 复制为该目录的 `build/day.jpf` 后执行其 `bash build.sh`。原版 EXE 随 P1 一起保存。A.1 的图层和渲染器在 `heritage/Stage-A1`，其历史 ZIP 的校验值在 `heritage/archives`。整包原始归档保存在原工作区，当前源码恢复直接使用仓库中的资源。

正式版本使用独立标签。后续功能通过分支提交，在 main 保持可构建的版本。Windows 运行包作为对应版本的 Release 附件，工程资源按 Git 或 Git LFS 版本化。

参考编译器为 `x86_64-w64-mingw32-g++-posix (GCC) 14-posix`。
