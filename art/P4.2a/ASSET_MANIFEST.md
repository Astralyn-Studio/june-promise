# 文件索引

OpenAI 图像工具参考编辑生成 PNG，保留实际原始尺寸和同名 prompts 文本。无超分、拼接、分块放大或写实三维渲染。所有图片均为静帧，独立原画不含倒计时。

|plates 文件|像素|输入及用途|
|---|---|---|
|sun.png|1672 × 941|依次参考 P4.1 的 B-day、A-clear、C-day，第一遍融合|
|clear.png|1671 × 941|以 sun 为参考，重点重绘窗帘、墙面、投影及花，晴天定稿候选|
|neutral.png|1671 × 941|参考 clear，去强直射，中性底图探索|
|cloud.png|1671 × 941|参考 clear，阴天|
|rain.png|1670 × 941|参考 clear，雨天开灯|
|dusk.png|1670 × 941|参考 clear，黄昏|
|night.png|1670 × 941|参考 clear，夜间开灯|

review 目录为 JPEG 评审输出。clear 和 dusk 是 P3 合成板书的版本。weather 排列五幅示例和无字的中性稿。timeline 比较 P3、P4.1 B 和本轮合成稿。details 采用原图像素裁取局部再排版。windbell 是面板离屏渲染结果缩排。chalk 验证不同位数，scale 左列原设置 100%，右列 92%。proof 包含验证代码和数据。SHA256SUMS 覆盖除自身以外的阶段文件。
