# 文件索引

|文件|实际像素|参考来源及用途|
|---|---|---|
|reference/P3-day.jpg|1672 × 941|P3 的 design/P3.1/assets/day.jpg 原样复制，日间对照|
|paintings/A-day.png|1672 × 941|P3 日景衍生，A 初稿留档|
|paintings/A-clear.png|1671 × 941|参考 A 初稿重画，A 参评日景|
|paintings/A-night.png|1670 × 941|参考 A 参评日景，灯下新月|
|paintings/B-day.png|1672 × 941|P3 日景衍生，B 参评日景|
|paintings/B-rain.png|1671 × 941|参考 B 日景，雨后蓝调|
|paintings/C-day.png|1672 × 941|P3 日景衍生，C 参评日景|
|paintings/C-sunset.png|1671 × 941|参考 C 日景，日落|
|review/Morning.jpg|2536 × 1710|P3 和三幅日景缩排|
|review/Details.jpg|2258 × 1530|四行，源像素 1∶1 局部排版，JPEG 展示|
|review/AfterSchool.jpg|1390 × 1868|三套氛围图缩排，依次为 C、B、A|

原画采用 OpenAI 图像生成工具参考图编辑。每张 PNG 在 prompts 下有同名英文创作提示词，参考顺序见上表。生成结果存在随机性，恢复请使用原 PNG。没有超分辨率、分块重绘或人工放大。对比页仅用于展示，尺寸不代表原画精度。gallery.html 仅依赖相对路径图片，解压后可离线浏览。sheets.cjs 用于排版，依赖 Node.js、sharp 和思源系 Noto CJK 字体。verify-gallery.cjs 为开发测试，另需 Playwright 和 Chromium。SHA256SUMS 覆盖本目录除清单自身外的所有文件。
