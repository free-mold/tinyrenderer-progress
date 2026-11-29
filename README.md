# tinyrenderer-progress

个人计算机图形学课程大作业，基于 ssloy/TinyRenderer 官方教学项目学习 CPU 软件渲染。本仓库用于记录个人实践，非 TinyRenderer 官方仓库。

课程项目将比较同一带纹理模型在网格简化前后的轮廓、着色效果和三角形质量。

## 2026-11-29 · 官方示例复现与光照实验

在 Windows 上使用 MinGW g++ 编译并运行 [Dmitry V. Sokolov 的 TinyRenderer](https://github.com/ssloy/tinyrenderer)。示例模型 `diablo3_pose` 包含 2,519 个顶点和 5,022 个三角面，成功加载了漫反射、法线和高光贴图。

本次实验在上游渲染器的基础上做了两项调整：

1. **图像输出**：改用无压缩 TGA 保存 800 × 800 像素的渲染结果，再转成 PNG 以便查看。
2. **光照对照**：固定模型、相机和材质，将光照方向从 `(1, 1, 1)` 改为 `(-1, 1, 1)`。两张图的轮廓一致，脸部和盔甲的明暗分布随光照方向改变。

## 下一步

试渲染候选模型 [Antique Camera](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/AntiqueCamera)，检查机身和三脚架的材质。后续将在相同视角下比较不同减面比例，观察镜头圆边与支架连接处的变化，并记录三角面数、网格质量和渲染耗时。
