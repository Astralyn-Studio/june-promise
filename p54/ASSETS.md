# 极致画境 · 美术分层及来源

底图来自本工程 art/P4.2a/plates/neutral.png（1671×941），窗景使用仓库 pudong/window.png，色键继承 dusk 与 night。既有 P5 线稿和 P5.2 修饰保留，粉笔字仍由独立 chalk.zst 生成。原画制作记录和来源以 art/、p5/ 内说明为准，未另行取得底图的商业授权证明。

本次手工指定矢量轮廓、透视、笔触走向、色阶及遮挡，分布细节由确定性过程生成。执行 EXPORT_LAYERS=1 node pudong/pack.cjs 生成 build/p54 与 build/master。相机坐标 1671×941，输出 3840×2160，矢量直接在目标尺寸栅格化。每层 SVG 可继续修改，透明 PNG 含遮挡裁切。没有整幅重新绘制，非矢量部分仍受低分辨率底画限制。

| 层 | 内容 |
| --- | --- |
| interior | 灯罩、金属高光、接触阴影、透视砖缝和前景飞机 |
| slate | 板擦轨迹、单色虚线航迹、星点与粉笔 |
| maple | 十二张桌面木纹、边缘、磨损，用原画颜色保护遮挡物 |
| paper | 双页、翻起的纸角、铅笔、星轨手账及书签 |
| flowers | 绣球花和夹在书里的小花 |
| sash | 窗框线与玻璃压条 |
| veil | 从 p52/veil.svg 衍生的 882×1322 窗纱透射图，覆盖 384×576 的局部光场 |

新增图层由本次开发在原仓库画面上制作，未引入外部图库、字体文件或音乐。源码和原素材遵循各自原有授权，不扩大转授权范围。演示字幕使用系统 Noto CJK，字体不嵌入运行包。

构建后运行 g++ -O3 -pthread -std=c++17 p54/masks.cpp -lzstd -o build/masks && build/masks。生成的 PGM 均可用图像软件直接读取。materials 每 25 灰阶依次对应房间、黑板、墙、木、地砖、门、课桌、玻璃、灯、钢。receiver 为入射候选权重，direct 文件是公开点夏至 17 时 30 分的无遮挡几何通量。sky、glass、landscape、foliage 遮罩以左上角为原点，依据运行时颜色与山脊近似分区，未分离每片树叶或每栋建筑。云、树梢、浮尘、雨丝、水珠及其运动在运行时生成。

原资产沿用 [P5 来源与许可](../p5/ASSETS.md) 和 [原画清单](../art/P4.2a/ASSET_MANIFEST.md)。UI 字体采用 SIL OFL，Zstandard 解码器的许可证随包。Open-Meteo 模式网格和 GeoNames 按 CC BY 4.0 署名。详见 portable 下的说明及许可证。
