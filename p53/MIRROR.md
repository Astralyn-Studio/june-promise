# 国内镜像与双平台发行

GitHub 保持为源码与 Windows 包的唯一上游。Gitee 现有镜像拥有 Git 同步职责。本工作流只读取两端标签，等待镜像最多两分钟，不创建或移动 Gitee 引用，不改镜像规则。不要把私人配置放到 portable 或工作流产物中。

1. 在 [Gitee 私人令牌](https://gitee.com/profile/personal_access_tokens) 创建仅供发行使用的令牌，使用有 Astralyn/june-promise 写权限的账户，授予项目发行与附件写入所需的 projects 权限。若已有适用令牌，直接复用。
2. 在 [GitHub 仓库 Actions Secrets](https://github.com/Astralyn-Studio/june-promise/settings/secrets/actions/new) 添加 Repository secret，名称为 GITEE_TOKEN，值为令牌。不要放在变量、源代码、URL、聊天或日志中。
3. 到 [开发分支工作流列表](https://github.com/Astralyn-Studio/june-promise/actions/workflows/windows-preview.yml?query=branch%3Adev%2Fp5-render-performance) 选择最近一次发行，打开 mirror 作业，使用 Re-run jobs 重新运行该作业。若无重运行入口，在开发分支的 .github/release/mirror.request 增加一行日期，提交信息含 [mirror]。此路径仅核验和补发，不会重建软件或替换 GitHub 历史包。
4. 以后在本分支先推送目标提交。填写 .github/release/preview.env 的完整 SHA、标签和预期 EXE SHA-256，更新中文 NOTES.md。以包含 [preview] 的提交推送发行配置。可预先创建相同目标的 GitHub 标签及预发布草稿。工作流重新构建并验证，在 Windows runner 离线启动后发行 GitHub 预览，然后执行镜像。若缺密钥，mirror 会打印只读警告和缺项。成功以作业摘要中每个标签的两个附件均已下载并逐字节一致为准。
5. 检查 [Gitee 发行版](https://gitee.com/Astralyn/june-promise/releases)。镜像只下载 GitHub 已公开的 ZIP 与 SHA-256，核对资产摘要、文件白名单、标签和预发布状态。历史三个 ZIP 固定摘要，文件名字节按旧包保留。现有说明或附件冲突时停止，禁止覆盖。若出现权限错误先修复令牌再执行。缺少标签时先等待仓库原有同步完成。未修改默认分支，手动触发以开发分支推送或重跑为准。
