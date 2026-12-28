# 风物与流光 · 资产与分层

底图继承项目自有工程中的 P4.2a 参考编辑稿，保持左窗、黑板、题匾、课桌、讲台、门、纸飞机、盆花和书本的位置。校园、山脊与植被沿用原创场景。树种、云影、灯光衰减、地面反光、积雪与湿润度为视觉估计。AI 原画的来源记录见 [P4.2a 清单](../art/P4.2a/ASSET_MANIFEST.md)。本阶段沿用项目素材权限，未另行授予第三方再分发许可。

| 来源与版本 | 分辨率或表达 | 在 P5 中的用途 |
|---|---|---|
| art/P4.2a/plates/neutral.png | 1671×941 | 中性教室、透视、材质分区与大面积颜色 |
| 同目录 dusk.png、night.png | 各 1670×941 | 模糊后与中性稿求增益，指导夕照和灯光，保留结构 |
| pudong/window.png 与 window.txt | 1671×941，项目补绘 | 无窗纱的校景及隐藏窗框，使用左上区域 |
| pudong/chalk.zst | 1536×1536，单格 384×384 | 原粉笔透明度图集。各输出档位用 5×5 子像素采样合成独立板书 |
| p5/master.cjs | P5 原创程序绘制，3840×2160 | 固定种子生成桌面木纹和包边、黑板粉尘、桌椅五金、书页、灯管和窗框描线，按材质限制覆盖 |
| p5/gauze.svg | P5 原创矢量，882×1322 局部 | 透明薄纱、织纹、两重滚边。实际按输出档位变形采样 |
| src/finish.hpp | 1920×1080、2560×1440、3840×2160 | 原生分辨率的板书、窗纱、枝叶簇、细节重建与分块缓存 |
| src/room.hpp、lighting.hpp、pudong.hpp | 1672×941 基础光场，米制代理表面 | 室内底色、受光面、直射投影、间接光、灯具、黑板保护区和挂钟 |
| src/glazing.hpp、weather.hpp | 384×576 左窗局部基础场和动态粒子 | 玻璃、窗框、天际线、远山、中景校园、近树、风、云、雪和雨水。右侧门玻璃单独调光 |
| windbell/atlas.bin、src/ui.otf、windbell/chime.ico | P3 UI 图集、字体与图标 | 保留项目原界面。字体沿用 Noto、Liberation 及 June UI 子集的 SIL OFL，见 portable 中各许可文本 |
| vendor/zstddeclib.c、upstream/render-engine/wind.h | 继承解码器、项目渲染源 | Zstandard 许可见 portable/ZSTD-LICENSE.txt。运行时静态链接解码器 |
| Open-Meteo、GeoNames | 默认浦东参考点与附近模式网格 | CC BY 4.0，署名、单位转换和使用情景见 [便携说明](../portable/使用说明.txt) |

## 母版与有效分辨率

运行 build.sh 或 pudong/check.sh 会在 build/master 输出无板书无纱的 classroom.png、可编辑的 linework.svg 和以 128 为零的亮度细节图 detail.png。原始图像、矢量窗纱和程序生成层可从源码重建。pudong/pack.cjs 将三个尺寸的材质亮度残差、纱帘 alpha 与原有照明键打进 JP50，运行时只解压当前档位。生成的教室母版是中性底片，最终预览使用 build/stills/master.png。

这是基于低分辨率原画的分层高分辨率重构。独立笔触、材质、纱帘和字形具有对应高分辨率采样。桌椅与书本轮廓、墙面、花草、远景和玻璃雨滴仍部分依赖原稿或低分辨率场。残差以亮度方式融入原画，运行画面会随光照变化。未达到全部构件逐笔原生 4K 重绘，细小边沿仍可能偏软。对照见 [同中心、每个像素原尺寸裁切](evidence/p5/crops.jpg)。
