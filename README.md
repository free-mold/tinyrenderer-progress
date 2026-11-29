# tinyrenderer-progress

个人计算机图形学课程大作业，基于 ssloy/TinyRenderer 官方教学项目学习 CPU 软件渲染。本仓库用于记录个人实践，非 TinyRenderer 官方仓库。

## 运行当前版本

Windows 下准备好 MinGW g++（已使用 8.1.0 编译），下载并解压本仓库，在根目录的 PowerShell 运行：

```powershell
.\demo_materials.cmd
```

脚本从源码编译，再绘制一个含四个三角面的 OBJ。左侧使用木纹，右侧使用金属纹，两张 PNG 纹理通过 MTL 中的 `map_Kd` 加载。输出文件为 `results/materials/reference_raw.tga`。

![双材质渲染](results/materials/two_materials.png)

## 项目实现和验证

- [边函数光栅化器](src/rasterize_edges.cpp)采用像素中心采样、共享边归属规则、深度测试和透视校正插值。相机变换、基础几何、着色与图像读写参考 [TinyRenderer](https://github.com/ssloy/tinyrenderer)，上游许可见 [LICENSE](src/LICENSE.txt)。
- 模型加载器按三角面读取位置、法线和 UV，支持 `mtllib`、`usemtl`、`Kd` 和 `map_Kd`。使用 [stb_image](src/third_party/stb_image.h) 解码材质贴图。
- 在根目录运行 `experiments\check_edges.cmd` 可复现[遮挡和共享边检查](results/04_edge_case.png)。交换绘制顺序后图像完全相同，1,286 个重叠像素均显示前景颜色。两三角形拼成的 96 × 96 正方形内部没有漏画或重复覆盖。

## 古董相机网格简化实验

![三个面数版本的同视角渲染，底部为连接处细节](results/03_edges_mesh_comparison.png)

在同一台电脑上，以相同相机、光照和 800 × 800 分辨率交替渲染三组模型。每组预热一次、测量九次，下列数值为绘制阶段的中位数，模型读取和写图另计。

- 原模型：20,066 面，84.05 ms。
- 保留约 50%：10,031 面，69.73 ms。相对原图有 97 个像素在背景与模型之间发生切换。
- 目标保留 20%，实际保留 25.3%：5,081 面，54.78 ms。相对原图有 6,187 个像素发生上述切换，机身连接处出现可见缺口。

在本次视角下，50% 版本节省约 17% 的绘制时间，同时较好地保留了外形。[新版逐轮计时](experiments/edges_render_times.csv) · [原始网格统计](experiments/original.csv) · [50% 网格统计](experiments/half.csv) · [25.3% 网格统计](experiments/fifth.csv)

模型与贴图来源为 UX3D / Maximillan Kamps 的 [Antique Camera](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/AntiqueCamera)。资产页标注 CC0，支架上的 UX3D 标识另有说明。图中使用简化的 Phong 着色。仓库提供实验结果与双材质示例；古董相机完整复现流程、课程报告和演示仍待整理。

## 2026-11-29 · 官方示例复现与光照实验

在 Windows 上使用 MinGW g++ 编译并运行 [Dmitry V. Sokolov 的 TinyRenderer](https://github.com/ssloy/tinyrenderer)。示例模型 `diablo3_pose` 包含 2,519 个顶点和 5,022 个三角面，成功加载了漫反射、法线和高光贴图。

本次实验在上游渲染器的基础上做了两项调整：

1. **图像输出**：改用无压缩 TGA 保存 800 × 800 像素的渲染结果，再转成 PNG 以便查看。
2. **光照对照**：固定模型、相机和材质，将光照方向从 `(1, 1, 1)` 改为 `(-1, 1, 1)`。两张图的轮廓一致，脸部和盔甲的明暗分布随光照方向改变。
