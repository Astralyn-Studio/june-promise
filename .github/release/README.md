# Windows x64 预发布流程

工作流位于 `.github/workflows/windows-preview.yml`。在 `dev/p5-light-and-weather` 上更新并推送 `preview.env` 和 `NOTES.md`，或者在 Actions 中选择该分支运行 **Publish Windows x64 preview**。

- `TAG` 使用新的预发布标签，例如 `v0.6.1-preview`。
- `TARGET` 使用已验证且位于该开发分支历史上的完整提交 SHA。标签指向该提交。
- 如果有以相同工具链验证过的 EXE，填写 `EXPECTED_EXE_SHA256`。新版本若尚无参照 EXE，可留空。
- 中文说明应和所选提交对应，并如实记录真机验证及运行限制。

构建任务使用只读权限，按目标提交编译、测试并生成可解压运行的 Windows x64 ZIP 和 SHA-256 清单。发布任务使用 Actions 内置令牌及 `contents: write` 权限，先上传到草稿并回下载校验，然后公开为 Pre-release。无需配置个人访问令牌。

已有标签指向不同提交时流程会停止。已有附件会被下载核对，流程不会覆盖附件。上传失败后优先在原运行中选择 **Re-run failed jobs**，这样会继续使用原构建任务的 ZIP 和校验清单。发布后在 Actions 日志查看远端 Release 与附件地址。

P5.2 起使用 Python 3 的 package.py 创建平铺便携 ZIP，检查非 ASCII 文件名标志、清单、CRC 及隐私配置排除。工作流使用 UTC 和目标提交日期固定每个条目的时间。发版前核实中文标题与说明、运行版本及测试过的二进制摘要。

### 草稿创建被拒绝时

在运行日志确认失败位于创建草稿，检查该运行的写权限、新标签和草稿状态。v0.6.2-preview 在本次工作流修改后出现过这种情况。维护者可用有权限的 GitHub CLI 在核实标签指向 TARGET 后，以相同标签、目标、标题与 NOTES.md 创建空的预发布草稿。使用 `--verify-tag --draft --prerelease --latest=false`。随后仅重跑原运行失败的发布任务。脚本按既有草稿补附件并验证。切勿移动已有标签、删除已公开版本或在校验不一致时覆盖附件。下一版建议在发版前独立提交工作流修改，使发行目标已经包含相同工作流。

## dev/p5-visual-remaster

发行目标先包含工作流本身，另一个带 [preview] 的提交才更新发行参数。工作流使用 build.sh 生成的同一份 JP50 数据运行回归，预期 EXE 的 SHA-256 不符就停止。镜像任务 --current-only 只补当版。历史发行仍可用原脚本按需单独检查。仓库镜像负责同步分支和标签。

如果镜像任务显示只读，打开 https://gitee.com/profile/personal_access_tokens 创建有该仓库发行及附件写入权限的令牌。到 https://github.com/Astralyn-Studio/june-promise/settings/secrets/actions/new 将其保存为 GITEE_TOKEN。只在仓库 Secrets 中填入。镜像分支和标签一致后，在原工作流的 mirror 作业选择 Re-run jobs，或修改 .github/release/mirror.request 并用带 [mirror] 的提交单独触发。成功标准是回读说明和两个公开附件且字节一致。

## dev/p5-adaptive-performance

P5.5 延用预发布流程。标签、源码哈希与本机 EXE 哈希固定后，由带 [preview] 的发行提交触发构建及 Win32 合成宿主验证。镜像阶段只处理本次版本。若授权稍后才可用，在本分支向 mirror.request 追加一行版本和重试日期，提交信息含 [mirror]，只运行镜像。原版本不重新构建，不覆盖已有附件。
