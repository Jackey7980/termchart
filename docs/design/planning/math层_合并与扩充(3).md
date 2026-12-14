# L03_math 数学库层结构文档（3D/4D 全量扩充修订版）

> 修订要点：`math3d`/`math4d` 并入本层；新增 `numeric/`、`shape/` 两个子模块；`spatial3d` 补齐栅格化与着色、空间索引、实体建模、场与等值面；`spatial4d` 补齐 SO(4) 与 4D 拓扑；`signal/` 补 FFT 与重采样；与既有 `geom/`/`matrix/`/`mesh/` 的重叠项全部去重。详见最后一节修订记录。

---

## 1. 层定位

L03 是**纯粹的数学引擎**，作为所有算法的基础层存在，向上为排版、图表、3D/4D 渲染提供标量、向量、矩阵、几何、随机、统计、插值、信号、数值、形状、网格、空间变换、拓扑、标量场、栅格化能力。

边界约束：L03 只提供纯数学。它不理解任何业务概念，不持有“基线”“CJK 宽度”“字形”这类领域语义；同一条铁律现在也适用于数据——L03 不持有点云、体数据、表格，只接受 `span`/`strided_span`，容器由上层提供（见 5.9）。

合并前，3D/4D 是挂在 L3 的两个独立模块（各 3 个文件）。它们的依赖域与本层完全重合，只依赖 `core` 与标准库，按“依赖域相同即目录”的判据并入本层。层号本身并未换来任何访问权：`math3d=3` 与 `ingest`/`scale` 同级，`io`(2)、`color`(2) 一个都没用到。

本次扩充的取向是**大而全且可验收**：三维补齐到“变换 → 栅格化 → 着色 → 拓扑 → 场 → 分析”的完整管线，四维补齐到 SO(4) 群论层面；二维图形学（描边、布尔、填充、折线简化）单独成 `shape/`，因为图表与地图都吃它。每一项都必须有算法出处、复杂度、不变量测试与失败策略。

该层内部按能力域划分为 **13 个子模块**，统一由聚合头 `math.hpp` 对外暴露（使用限制见 5.4）。

---

## 2. 目录树

```text
L03_math/
├── math.hpp                     # 总聚合头（内部禁用，见 5.4）
├── strided_span.hpp             # 跨层边界：指针+维长+步长，零拷贝承载非连续视图（见 5.9）
│
├── scalar/                      # 标量底层（7）
│   ├── scalar_base.hpp          # sign, approx_eq, clamp, wrap, remap, frac, safe_div
│   ├── easing.hpp               # 全套缓动：in/out/in-out，弹性、弹跳、回退
│   ├── trig_ext.hpp             # 角度弧度、wrap_angle、pingpong、锯齿波、三角波
│   ├── approx.hpp               # 快速 sqrt、快速 atan
│   ├── special_scalar.hpp       # 伽马、sigmoid、logit、softplus、sinc、阶乘、组合数
│   ├── fixed_point.hpp          # 16.16/24.8 定点：子像素坐标与深度键，跨平台逐位一致（见 8.6）
│   └── safe_math.hpp            # 饱和转换、溢出检查、NaN/Inf、Kahan 求和（第 8 节）
│
├── vec/                         # 向量（2/3/4 维，Unit<N,Scalar> 泛化）（4）
│   ├── vec2.hpp / vec3.hpp / vec4.hpp
│   └── vec_utils.hpp            # 插值、限长、反射、折射、投影、正交、子向量提取 xyz(v)/xy(v)
│
├── matrix/                      # 矩阵与变换（6）
│   ├── mat2.hpp / mat3.hpp / mat4.hpp
│   ├── mat2x3.hpp               # 2D 仿射
│   ├── mat_decompose.hpp        # 位移、旋转、缩放、剪切分解
│   └── mat_eigen.hpp            # 对称特征分解（Jacobi）
│
├── geom/                        # 几何原语（10）
│   ├── aabb.hpp                 # 扩展为 Box<N,Scalar>
│   ├── segment.hpp / ray.hpp
│   ├── circle.hpp / plane.hpp / ellipse.hpp
│   ├── bezier.hpp               # 求值、导数、包围盒、求根、长度
│   ├── spline.hpp               # Catmull-Rom、B样条、Hermite
│   ├── polygon.hpp              # 面积、重心、点包含、合并、绕序校正
│   └── arc.hpp                  # 圆弧、扇形、弓形、椭圆弧
│
├── random/                      # 可复现随机（3）
│   ├── random.hpp               # 均匀、整数、高斯、泊松、指数
│   ├── random_distro.hpp        # 圆盘、球面、半球、环面、多边形内
│   └── random_sobol.hpp         # 低差异序列（Sobol/Halton）
│
├── stats/                       # 统计（4）
│   ├── stats.hpp / stats_filter.hpp / stats_histogram.hpp / stats_fit.hpp
│
├── interpolate/                 # 插值（3）
│   ├── interp_1d.hpp / interp_2d.hpp
│   └── interp_scattered.hpp     # Shepard/IDW、RBF
│
├── signal/                      # 信号处理（5）
│   ├── signal_window.hpp / signal_deriv_integral.hpp
│   ├── signal_fft.hpp           # 基 2 / Bluestein、实数 FFT、功率谱
│   ├── signal_convolve.hpp      # 直接/FFT/可分离卷积
│   └── signal_resample.hpp      # 多相重采样、抗混叠抽取
│
├── numeric/                     # 数值方法（8）
│   ├── root_finding.hpp         # 二分、牛顿、割线、Brent
│   ├── quadrature.hpp           # Gauss-Legendre、自适应 Simpson；面积/体积/质心
│   ├── ode.hpp                  # Euler/中点/RK4/Verlet/自适应
│   ├── optimize.hpp             # 梯度、共轭梯度、Levenberg-Marquardt
│   ├── sparse.hpp               # CSR、SpMV、共轭梯度
│   ├── matrix_solve.hpp         # LU / QR / Cholesky / 薄 SVD / 最小二乘
│   ├── pca.hpp                  # 主成分、平面拟合、OBB 轴估计
│   └── ransac.hpp               # 鲁棒拟合：直线/平面/圆/球
│
├── shape/                       # 二维图形学（12）
│   ├── polyline_simplify.hpp    # Douglas-Peucker、Visvalingam
│   ├── polyline_smooth.hpp      # Chaikin、Catmull-Rom 重采样
│   ├── polyline_offset.hpp      # 折线偏移、圆角/斜接
│   ├── curve_measure.hpp        # 弧长参数化、按弧长取点、切线
│   ├── bezier_fit.hpp           # Schneider 曲线拟合（折线→贝塞尔）
│   ├── stroke.hpp               # 描边：宽度、连接、端点、虚线
│   ├── fill_rule.hpp            # even-odd / nonzero、扫描线填充
│   ├── boolean2d.hpp            # 多边形并/交/差
│   ├── hatch.hpp                # 剖面线、点阵、图案填充（只输出线段集合）
│   ├── contour2d.hpp            # marching squares → 等值线 + 简化 + 平滑
│   ├── convex2d.hpp             # 2D 凸包、最小面积外接矩形、旋转卡壳、最小包围圆
│   ├── rounded_rect.hpp         # 圆角矩形、胶囊、弧段采样
│   └── detail/scanline_core.hpp # 内部：扫描线求交内核（fill_rule / hatch / boolean2d 共用）
│
├── mesh/                        # 网格（5）
│   ├── mesh_prim.hpp            # 平面、圆环、球、柱、胶囊、锥
│   ├── mesh_utils.hpp           # 法线/平滑组、切线、包围盒、邻接、边折叠辅助
│   ├── mesh_simplify.hpp        # QEM 简化
│   ├── mesh_repair.hpp          # 焊接、去退化、补洞、朝向统一
│   └── mesh_io.hpp              # OBJ / PLY / STL 解析
│
├── spatial3d/                   # 三维语义（原 math3d）（61）
│   ├── mat4.hpp / affine3.hpp / pose.hpp
│   ├── transform.hpp            # compose/decompose/look_at/perspective/ortho/auto_fit
│   ├── transform_stack.hpp      # 变换栈（场景图 push/pop）
│   ├── rotation.hpp / quat.hpp / euler.hpp / dual_quat.hpp
│   ├── projection.hpp / viewport.hpp
│   ├── camera.hpp / camera_controller.hpp
│   ├── frustum.hpp / clip.hpp / clip_planes.hpp / lod.hpp
│   ├── triangle.hpp / intersect3.hpp / obb.hpp / sphere.hpp
│   ├── half_edge.hpp            # ★ 半边结构：邻接/边界环/非流形检测（拓扑类算法的底座）
│   ├── bbox_tree.hpp            # 静态 BVH（SAH 构建、遍历、批量剔除）
│   ├── octree.hpp / kd_tree.hpp / quadtree.hpp
│   ├── spatial_hash.hpp         # 均匀网格哈希（粒子邻域，比树更快）
│   ├── morton.hpp               # Z-order 编码 + 空间排序（缓存友好）
│   ├── pick.hpp                 # 射线拾取（BVH 加速）
│   ├── convex_hull.hpp / delaunay3d.hpp / voronoi3d.hpp / triangulate.hpp
│   ├── csg.hpp                  # 实体布尔（平面分类 + 裁面缝合）
│   ├── subdivision.hpp / remesh.hpp / smoothing.hpp
│   ├── sdf.hpp                  # 有符号距离场 + 平滑布尔
│   ├── marching_cubes.hpp / marching_tetrahedra.hpp
│   ├── dual_contouring.hpp / surface_nets.hpp
│   ├── level_set.hpp / fast_marching.hpp
│   ├── volume_grid.hpp          # ★ 规则体数据：origin+spacing+dims，三线性采样、梯度、降采样
│   ├── sample_triangle.hpp      # ★ 三角形→标量网格的离散采样（半平面+重心+属性插值）
│   ├── coverage.hpp             # ★ 子像素覆盖率、离散 MSAA 模式、面积估计
│   ├── depth_grid.hpp           # ★ 深度网格：span<float> + 比较归约（less/lequal/只测不写）
│   ├── polygon_offset.hpp       # 深度/线框偏移，防 z-fighting
│   ├── shadow_map.hpp           # 深度图 + PCF
│   ├── ao.hpp                   # 顶点 AO / 简化 SSAO
│   ├── tangent_space.hpp        # 切线/副切线、法线贴图采样
│   ├── texture.hpp              # UV 采样：最近邻/双线性/三线性、wrap、mip 选择
│   ├── atlas.hpp                # 图集打包（shelf/skyline）
│   ├── param_map.hpp            # UV 展开：调和映射 / LSCM 简版，含翻转检测
│   ├── curvature.hpp / feature.hpp / silhouette.hpp / hidden_line.hpp
│   ├── mesh_spectral.hpp / point_cloud.hpp
│
└── spatial4d/                   # 四维语义（原 math4d）（20）
    ├── mat5.hpp / transform4.hpp
    ├── rotation4.hpp            # 6 个旋转平面 + 双旋转
    ├── so4.hpp                  # SO(4) 分解/对数/指数（插值的唯一正确做法）
    ├── so4_sampling.hpp         # SO(4) 均匀采样（对称检测、点云增强）
    ├── rotor4.hpp               # 几何代数 rotor
    ├── projection4d.hpp / camera4.hpp
    ├── hyperplane.hpp / slice.hpp / simplex4.hpp
    ├── polytope.hpp / hull4.hpp / delaunay4.hpp / bounds4.hpp
    ├── interp4.hpp / field4.hpp / field4_ops.hpp / marching4.hpp
    └── hopf.hpp                 # Hopf 纤维化参数化（S³ → S² 的映射）
```

### 2.1 迁入条目

```text
原 math3d/
├── vec3.hpp      → 删除（与 vec/vec3.hpp 同一实现写两遍，见 5.1）
├── mat4.hpp      → spatial3d/mat4.hpp
└── camera.hpp    → spatial3d/camera.hpp

原 math4d/
├── vec4.hpp      → 删除（同上）
├── mat5.hpp      → spatial4d/mat5.hpp
└── camera4.hpp   → spatial4d/camera4.hpp
```

### 2.2 与既有子模块的重叠消解

| 原拟新增 | 已有实现 | 处置 |
| --- | --- | --- |
| `aabb.hpp` | `geom/aabb.hpp` | 不新建，扩展为 `Box<N,Scalar>` |
| `plane.hpp` / `ray.hpp` / `polygon.hpp` | `geom/*` | 不新建，补 3D 语义（`signed_distance`、OBB 求交、绕序校正） |
| `mat3.hpp` / `mat4.hpp` | `matrix/*` | `matrix/` 留纯代数，`spatial3d/mat4.hpp` 只加语义 |
| `affine.hpp` | `matrix/mat_decompose.hpp` | 分解留 `matrix/`，`affine3.hpp` 只做分离存储 |
| `normals.hpp` | `mesh/mesh_utils.hpp` | 不新建，扩展平滑组 |
| `simplify.hpp` | `mesh/mesh_utils.hpp` | 升格为 `mesh/mesh_simplify.hpp` |
| `contour2d` 曾在 chart 规划 | — | 归 `shape/`：只吃 `span` + 网格尺寸，与图表无关 |
| `vec_swizzle.hpp`（上一版） | `vec/vec_utils.hpp` | **删除**：分量重组必须返回“引用组合”，与 `data[N]`+自由函数模型冲突，且实际用法只是取子向量，并入 `vec_utils.hpp` |
| `scanline` 内核（`fill_rule`/`hatch`/`boolean2d` 各写一份） | — | 抽出 `shape/detail/scanline_core.hpp` 内部共用，不进公开 API |
| `volume` 体数据视图（曾拟放 chart） | — | 归 `spatial3d/volume_grid.hpp`：切片/体渲染/等值面三处共用同一套 `origin+spacing+dims` |
| 半边缘检测（曾散在 `remesh`/`mesh_spectral`） | — | 归 `spatial3d/half_edge.hpp`，避免每个拓扑算法各建一次邻接 |

### 2.3 规模

| 项 | 合并前 | 合并后 |
| --- | --- | --- |
| 子模块数 | 9（本层）+ 2（独立模块） | 13 |
| 模块登记条目 | 3 | 1 |
| `spatial3d` 头数 | 3 | 61 |
| `spatial4d` 头数 | 3 | 20 |
| `shape/` 头数 | 0 | 12 |
| `numeric/` 头数 | 0 | 8 |
| `scalar/` 头数 | 6 | 7 |
| `vec/` 头数 | 5 | 4 |

---

## 3. 模块明细

### 3.1 入口

| 文件 | 职责 |
| --- | --- |
| `math.hpp` | 总聚合头，内部禁用（5.4） |
| `strided_span.hpp` | 跨层数据边界；**没有** `DataArray → span` 隐式转换（5.9） |

### 3.2 既有子模块（一览）

| 子模块 | 文件数 | 职责 |
| --- | --- | --- |
| `scalar/` | 7 | 数值基础、缓动、三角、近似、特殊函数、定点、安全数学 |
| `vec/` | 4 | `Unit<N,Scalar>` 与别名、向量工具、子向量提取 |
| `matrix/` | 6 | 2/3/4 阶、2D 仿射、分解、对称特征分解 |
| `geom/` | 10 | 包围盒、线段射线、圆/平面/椭圆、贝塞尔、样条、多边形、圆弧 |
| `random/` | 3 | 随机、分布、低差异序列 |
| `stats/` | 4 | 统计量、滤波、直方图/KDE、拟合 |
| `interpolate/` | 3 | 一维、双线性/双三次、散点插值 |
| `signal/` | 5 | 窗函数、差分积分、FFT、卷积、重采样 |
| `mesh/` | 5 | 基础网格、拓扑与法线、简化、修复、格式 |

### 3.3 spatial3d/ — 变换与相机（11）

| 文件 | 职责 |
| --- | --- |
| `mat4.hpp` | 4×4 齐次，行主序 `m[r*4+c]`，`transform`/`clip_w` |
| `affine3.hpp` | T/R/S 分离存储，复合与求逆不走 4×4 |
| `pose.hpp` | 位姿 `{Vec3 t; Quat q;}`：合成、求逆、`slerp`、矩阵互转 |
| `transform.hpp` | `compose`/`decompose`/`look_at`/`perspective`/`ortho`/`auto_fit` |
| `transform_stack.hpp` | 变换栈：场景图 push/pop，避免逐节点重算整链 |
| `rotation.hpp` | 旋转表示互转唯一真值 |
| `quat.hpp` | 四元数运算 |
| `euler.hpp` | 六种欧拉角序，万向锁显式标注 |
| `dual_quat.hpp` | 对偶四元数：刚体插值不失真 |
| `projection.hpp` | `perspective`/`ortho` + `unproject` |
| `viewport.hpp` | NDC→屏幕 / NDC→终端子像素（y 翻转 + 1:2 宽高比） |

### 3.4 spatial3d/ — 相机与可见性（6）

| 文件 | 职责 |
| --- | --- |
| `camera.hpp` | 轨道相机；矩阵缓存 + `project_batch` |
| `camera_controller.hpp` | `orbit`/`pan`/`zoom`/`dolly` 纯状态机 |
| `frustum.hpp` | 视锥六平面 + AABB/球剔除 |
| `clip.hpp` | 近平面裁剪（修 `w<=0` 丢线） |
| `clip_planes.hpp` | 任意多平面裁剪（剖切盒、截面限制） |
| `lod.hpp` | 按屏幕投影尺寸选层级 |

### 3.5 spatial3d/ — 求交与空间索引（11）

| 文件 | 职责 |
| --- | --- |
| `triangle.hpp` | 重心坐标、面法线、面积、最近点、Möller–Trumbore |
| `intersect3.hpp` | 球-球、盒-盒、线-盒、线-三角、三角-三角 |
| `obb.hpp` | 有向包围盒 + SAT |
| `sphere.hpp` | Ritter 包围球 + 最小包围球（Welzl） |
| `bbox_tree.hpp` | 静态 BVH：SAH 构建、遍历、批量视锥剔除、射线查询 |
| `octree.hpp` | 八叉树：点云/体素索引、半径查询 |
| `kd_tree.hpp` | kd 树：kNN、半径查询 |
| `quadtree.hpp` | 四叉树：二维聚合、热力/等值线加速 |
| `spatial_hash.hpp` | 均匀网格哈希：粒子邻域、去重、流体式查询 |
| `morton.hpp` | Z-order/Hilbert 编码与空间排序（缓存友好的遍历顺序） |
| `pick.hpp` | 射线拾取：命中面 + 重心坐标 |

### 3.6 spatial3d/ — 拓扑与实体（10）

| 文件 | 职责 |
| --- | --- |
| `half_edge.hpp` | 半边结构：`V/E/F` 邻接、边界环、非流形与孤立点检测、欧拉示性数；所有拓扑算法的公共底座 |
| `convex_hull.hpp` | 3D 凸包（增量法），顶点 + 面索引 |
| `delaunay3d.hpp` | 3D Delaunay 四面体化（Bowyer-Watson，含共面退化） |
| `voronoi3d.hpp` | Voronoi 单元（Delaunay 对偶） |
| `triangulate.hpp` | 耳切三角化：简单、带洞、退化共线 |
| `csg.hpp` | 实体布尔：union/intersect/subtract |
| `subdivision.hpp` | Catmull-Clark / Loop / 蝴蝶细分 |
| `remesh.hpp` | 各向同性重网格（目标边长 + 切向松弛） |
| `param_map.hpp` | UV 展开：调和映射（边界固定）/ LSCM 简版；返回 UV + **翻转三角形计数**（必须为 0 才算成功） |
| `smoothing.hpp` | Laplacian / Taubin（防收缩）/ 保体积 |

### 3.7 spatial3d/ — 标量场与体数据（8）

| 文件 | 职责 |
| --- | --- |
| `volume_grid.hpp` | 规则体数据 `{origin, spacing(3), dims(3), span<T>}`：三线性采样、梯度、沿轴降采样、切片取面；**允许各向异性 spacing**（`dx≠dy≠dz` 是最常见的真实情形） |
| `sdf.hpp` | SDF 基本体 + 平滑布尔（smin/smax） |
| `marching_cubes.hpp` | 256 项查表，15 种歧义面消解 |
| `marching_tetrahedra.hpp` | 四面体等值面：无歧义、拓扑干净（默认） |
| `dual_contouring.hpp` | 对偶等值面：保尖锐特征 |
| `surface_nets.hpp` | 快速等值面：低内存、无查表 |
| `level_set.hpp` | 水平集演化：迎风推进 + 重新初始化 |
| `fast_marching.hpp` | 快速行进：距离场传播、实测地距离 |

### 3.8 spatial3d/ — 离散采样与着色支撑（9）

这一组的共同性质只有一条：**输入是几何，输出是标量网格或标量数组，从不输出图像**。整个子模块里没有像素、没有颜色、没有字符、没有图像格式；调用方给的是 `span<float>`（值集合）与 `(w,h)`（尺寸），拿回的是“哪些位置被覆盖、覆盖多少、深度多少”。

因此它在语义上是“几何 → 标量的离散算子”，和 `marching_cubes`（几何 → 几何）、`contour2d`（网格 → 折线）、`field4`（标量网格视图）是同一类东西，不是渲染器。命名也按这个口径取：`sample_triangle`、`depth_grid`——不是 `raster`、不是 `framebuffer`。

| 文件 | 职责 |
| --- | --- |
| `sample_triangle.hpp` | 三角形在网格上的离散采样：半平面判定、重心插值、属性线性插值、长条裁剪；返回覆盖位图 + 可选属性缓冲 |
| `coverage.hpp` | 纯几何覆盖率：离散 MSAA 4×/8× 子样本模式、面积估计、边缘权重 |
| `depth_grid.hpp` | 深度网格 `{span<float> depth; w,h; compare;}`：`less`/`lequal` 比较归约、只测不写、resize；**只是“带比较的极小值归约”** |
| `polygon_offset.hpp` | 深度偏移与线框偏移（防 z-fighting 与线面共面闪烁） |
| `shadow_map.hpp` | 深度图生成（正交/透视）+ 3×3 PCF 采样 |
| `ao.hpp` | 顶点 AO（法线半球采样）+ 简化 SSAO（屏幕空间邻域） |
| `tangent_space.hpp` | 切线/副切线生成、法线贴图采样、TBN 变换 |
| `texture.hpp` | UV 采样：最近邻/双线性/三线性、wrap 模式、mip 选择 |
| `atlas.hpp` | 图集打包：shelf / skyline，返回 UV 矩形 |

### 3.9 spatial3d/ — 网格分析（6）

| 文件 | 职责 |
| --- | --- |
| `curvature.hpp` | 主曲率、高斯/平均曲率（离散 Laplace-Beltrami） |
| `feature.hpp` | 锐边、脊/谷线、边界环 |
| `silhouette.hpp` | 轮廓线：正/背面分界的边集 |
| `hidden_line.hpp` | 隐藏线：线段按深度缓冲逐点测试（与 chart 的 `hlr` 同级算法，此处只出可见段） |
| `mesh_spectral.hpp` | 拉普拉斯特征模态：低频形变、聚类、图分割 |
| `point_cloud.hpp` | 法线估计、体素下采样、ICP 配准、统计离群滤波 |

### 3.10 spatial4d/ — 四维空间（20）

4D 与 3D 的差别不在“多一维”，而在**旋转的自由度结构**：3D 旋转是 1 个平面，4D 是 6 个两两正交的平面，且允许两平面同时旋转（双旋转）。SO(4) 不是 SO(3) 的直积，而是 `SO(4) = (S³ × S³)/{±1}`，因此**任意 4D 旋转都能分解为两个等角旋转**——这是 4D 插值唯一正确的做法，也是 `so4.hpp` 必须存在的原因。

| 文件 | 职责 |
| --- | --- |
| `mat5.hpp` | 5×5 齐次矩阵 |
| `transform4.hpp` | 5×5 构造与分解：平移 / 6 平面旋转 / 缩放 |
| `rotation4.hpp` | 六个平面生成元 `rotate_plane(i,j,rad)` + `double_rotation(a,b)` |
| `so4.hpp` | SO(4) 分解/对数/指数：任意 4D 旋转 → 两平面 + 两角；插值走这里 |
| `so4_sampling.hpp` | SO(4) 均匀采样（对称检测、点云增强、旋转平均） |
| `rotor4.hpp` | 几何代数 rotor（无矩阵表示） |
| `projection4d.hpp` | 4D→3D：透视（`w` 作视深）与正交 |
| `camera4.hpp` | 4D 相机：姿态 + 6 平面角速度 |
| `hyperplane.hpp` | 超平面：`signed_distance`、与 4-单形求交 |
| `slice.hpp` | `w=c` 切 4D 体 → 3D 截面（逐胞求交 + 三角化） |
| `simplex4.hpp` | 4-单形：有向体积、重心坐标、包含判定、求交 |
| `polytope.hpp` | 正多胞体顶点边表（`detail/` 生成） |
| `hull4.hpp` | 4D 凸包（增量法） |
| `delaunay4.hpp` | 4D Delaunay（5-胞分解，4D Voronoi 的基础） |
| `bounds4.hpp` | 4D AABB / 包围超球 |
| `interp4.hpp` | 4D 插值（4-单形内重心插值） |
| `field4.hpp` | 4D 标量场视图：`span + 4 维尺寸 + 轴序` |
| `field4_ops.hpp` | 4D 场的梯度/散度/旋度、沿轴归约、重采样 |
| `marching4.hpp` | 4D 等值面 → 3D 曲面（逐 4-单形） |
| `hopf.hpp` | Hopf 纤维化：`S³ → S²` 的参数化与逆映射（4D 可视化的高阶结构） |

### 3.11 shape/ — 二维图形学（12 + 1 内部）

图表、地图、排版共用的二维几何处理。只吃 `Vec2` 与 `span`，不产 `Color`、不认识 `Scene`。

| 文件 | 职责 |
| --- | --- |
| `polyline_simplify.hpp` | Douglas-Peucker（保端点/保拓扑）、Visvalingam-Whyatt |
| `polyline_smooth.hpp` | Chaikin 切角、Catmull-Rom 重采样、按容差平滑 |
| `polyline_offset.hpp` | 折线偏移：圆角/斜接/平头、自交消解 |
| `curve_measure.hpp` | 弧长参数化、按弧长取点、切线/法线、等距采样 |
| `bezier_fit.hpp` | Schneider 拟合：折线 → 贝塞尔链，误差上界 |
| `stroke.hpp` | 描边：宽度、连接（miter/round/bevel）、端点（butt/round/square）、虚线相位 |
| `fill_rule.hpp` | even-odd / nonzero 判定、扫描线填充、孔洞处理 |
| `boolean2d.hpp` | 多边形并/交/差（Clipper 式，含自交消解） |
| `hatch.hpp` | 剖面线、点阵、网格、按密度分级的填充图案；**只输出线段集合**，输入只有多边形 + 角度 + 间距 + 相位 |
| `contour2d.hpp` | marching squares → 等值线 → 简化 → 平滑 → 闭合判定 |
| `convex2d.hpp` | 2D 凸包（Andrew 单调链）、最小面积外接矩形（旋转卡壳）、最小包围圆（Welzl）；标签框/朝向框/OBB2 的底座 |
| `rounded_rect.hpp` | 圆角矩形、胶囊、弧段采样（卡片/气泡/按钮） |
| `detail/scanline_core.hpp` | 内部：扫描线求交内核，`fill_rule`/`hatch`/`boolean2d` 共用；不进公开 API、不许跨子模块 include |

### 3.12 numeric/ — 数值方法（8）

| 文件 | 职责 |
| --- | --- |
| `root_finding.hpp` | 二分、牛顿、割线、Brent |
| `quadrature.hpp` | Gauss-Legendre、自适应 Simpson；面积/体积/质心 |
| `ode.hpp` | Euler/中点/RK4/Verlet/自适应步长（流线、粒子） |
| `optimize.hpp` | 梯度下降、共轭梯度、Levenberg-Marquardt、线搜索 |
| `sparse.hpp` | CSR、SpMV、共轭梯度（调和映射、谱分解底座） |
| `matrix_solve.hpp` | LU / QR / Cholesky / 薄 SVD / 最小二乘 |
| `pca.hpp` | 主成分、平面拟合、OBB 轴估计、维度约简 |
| `ransac.hpp` | 鲁棒拟合：直线/平面/圆/球，含内点阈值与迭代上界 |

---

## 4. 能力索引

| 能力域 | 对应文件 |
| --- | --- |
| 数值安全 | `scalar/scalar_base.hpp`、`scalar/safe_math.hpp` |
| **确定性/定点** | `scalar/fixed_point.hpp`（子像素坐标与深度键，跨平台逐位一致） |
| 缓动与波形 | `scalar/easing.hpp`、`scalar/trig_ext.hpp`、`signal/signal_window.hpp` |
| 频域 | `signal/signal_fft.hpp`、`signal_convolve.hpp`、`signal_resample.hpp` |
| 线性代数 | `vec/*`、`matrix/*`、`numeric/sparse.hpp`、`matrix_solve.hpp` |
| 鲁棒拟合 | `numeric/ransac.hpp`、`pca.hpp`、`stats/stats_fit.hpp` |
| 二维图形 | `shape/polyline_*.hpp`、`stroke.hpp`、`fill_rule.hpp`、`boolean2d.hpp`、`hatch.hpp`、`contour2d.hpp`、`bezier_fit.hpp`、`convex2d.hpp`、`rounded_rect.hpp` |
| 几何求交 | `geom/*`、`spatial3d/triangle.hpp`、`intersect3.hpp`、`obb.hpp`、`sphere.hpp` |
| 空间索引 | `spatial3d/bbox_tree.hpp`、`octree.hpp`、`kd_tree.hpp`、`quadtree.hpp`、`spatial_hash.hpp`、`morton.hpp`、`pick.hpp` |
| 变换与相机 | `spatial3d/transform*.hpp`、`pose.hpp`、`projection.hpp`、`viewport.hpp`、`camera*.hpp` |
| 裁剪与 LOD | `spatial3d/frustum.hpp`、`clip.hpp`、`clip_planes.hpp`、`lod.hpp` |
| 旋转表示 | `spatial3d/rotation.hpp`、`quat.hpp`、`euler.hpp`、`dual_quat.hpp`、`spatial4d/rotation4.hpp`、`so4.hpp`、`so4_sampling.hpp`、`rotor4.hpp` |
| 拓扑生成 | `spatial3d/half_edge.hpp`、`convex_hull.hpp`、`delaunay3d.hpp`、`voronoi3d.hpp`、`triangulate.hpp`、`spatial4d/hull4.hpp`、`delaunay4.hpp` |
| 实体建模 | `spatial3d/csg.hpp`、`sdf.hpp`、`subdivision.hpp`、`remesh.hpp`、`param_map.hpp`、`smoothing.hpp` |
| 体数据 | `spatial3d/volume_grid.hpp`、`spatial4d/field4.hpp`、`field4_ops.hpp` |
| 标量场 | `spatial3d/marching_*.hpp`、`dual_contouring.hpp`、`surface_nets.hpp`、`level_set.hpp`、`fast_marching.hpp`、`spatial4d/marching4.hpp`、`field4*.hpp` |
| **离散采样与深度归约** | `spatial3d/sample_triangle.hpp`、`coverage.hpp`、`depth_grid.hpp`、`polygon_offset.hpp` |
| **着色支撑** | `spatial3d/shadow_map.hpp`、`ao.hpp`、`tangent_space.hpp`、`texture.hpp`、`atlas.hpp` |
| 网格分析 | `spatial3d/curvature.hpp`、`feature.hpp`、`silhouette.hpp`、`hidden_line.hpp`、`mesh_spectral.hpp`、`point_cloud.hpp`、`mesh/mesh_simplify.hpp`、`mesh_repair.hpp` |
| 4D 空间 | `spatial4d/mat5.hpp`、`transform4.hpp`、`projection4d.hpp`、`camera4.hpp`、`hyperplane.hpp`、`slice.hpp`、`simplex4.hpp`、`polytope.hpp`、`bounds4.hpp`、`hopf.hpp` |
| 数值求解 | `numeric/quadrature.hpp`、`ode.hpp`、`optimize.hpp`、`root_finding.hpp` |

---

## 5. 架构评审与强制修正

以单向依赖铁律为准，以下 9 项必须在动土前焊死。

### 5.1 隐患一：两套 `Vec3` 是同一实现写两遍

`math3d/vec3.hpp` 是手写 `struct Vec3{double x,y,z}`；`math/vec/vec3.hpp` 是 `using Vec3 = Unit<3,double>`；`unit.hpp` 已有 CRTP 的 `dot/length/normalized`，`cross()` 已是仅 `Dim=3` 的自由函数，`.x/.y/.z` 是 `Dim=3` 偏特化的真实成员。两对布局完全相同。之前“两种语义”的说法是错的。

- 修正：`Vec3`→`Unit<3,double>`，`Vec4`→`Unit<4,double>`；删除两个手写文件；几何运算走自由函数；**不保留**别名头。

### 5.2 隐患二：`Unit<4>` 的命名成员必须与 2/3 维同构

三种做法都试过，各有硬伤：

| 方案 | 代价 |
| --- | --- |
| 引用成员 `Scalar& w;` | 破坏平凡可复制、破坏 `memcpy`、`sizeof` 翻倍 |
| 匿名 `union { struct{double x,y,z,w;}; double data[4]; }` | ① **union 内匿名 struct 是非标准扩展**（`-pedantic-errors` 直接报错，MSVC/GCC/Clang 各有细微差异）；② 读非活跃成员技术上是 UB；③ 构造函数里初始化哪个成员，各编译器历史上不一致 |
| 访问器 `Scalar w() const;` | `Unit<2>/<3>` 是 `v.x`，4 维却是 `v.w()`，泛型模板一套到底做不到 |

- 修正：**放弃匿名 union，也放弃再为 4 维发明新语法**。`Dim=4` 走 `Scalar data[4]` 唯一真值（与主模板现状一致，零改动、零 UB、零扩展依赖）。
- 一致性靠**自由函数**解决，不靠成员：

```cpp
// 对所有 Dim 只有一种拼写，泛型代码只认这个
template <std::size_t N, class S> constexpr S&       x(Unit<N,S>& v) requires (N > 0);
template <std::size_t N, class S> constexpr S&       y(Unit<N,S>& v) requires (N > 1);
template <std::size_t N, class S> constexpr S&       z(Unit<N,S>& v) requires (N > 2);
template <std::size_t N, class S> constexpr S&       w(Unit<N,S>& v) requires (N > 3);
```

- `Dim=2/3` 的 `.x/.y/.z` **保留为真实成员**（既有调用点一行不改），自由函数在其上转发；`Dim=4` 没有成员，只有 `data[4)` + 自由函数。
- 泛型代码写 `w(v)`，对 `Dim<4` 因 `requires` 约束**编译期报错**——这比静默返回 0 或静默别名更好，错误发生在实例化点。
- `static_assert` 钉死契约：`sizeof(Unit<4,double>)==32`、`is_trivially_copyable`、`is_standard_layout`、无 padding。
- 兜底：三平台 CI（GCC/Clang/MSVC，加 `-pedantic-errors`）+ `single_include` 重建后的读写往返测试。
- 连带补 `extern template Unit<4,float/double>`。

### 5.3 隐患三：`length`/`normalized` 的 `constexpr` 是假标记

`std::sqrt` 非 constexpr，这两个函数只能是 `inline`。手写版标的 `constexpr length()` 实际调不到。

- 修正：不再声称 `constexpr` 语义；编译期需要长度时用 `dot(v,v)` 的精确值，不开方。

### 5.4 隐患四：命名空间与聚合头

| 子模块 | 命名空间 |
| --- | --- |
| `spatial3d/` | `termchart::math::spatial3d` |
| `spatial4d/` | `termchart::math::spatial4d` |
| `shape/` | `termchart::math::shape` |
| `numeric/` | `termchart::math::numeric` |

不许平化到 `termchart::math`——那里已有 `Mat4`（`Matrix<4,4>` 别名），再放 3D 变换矩阵就撞名。`math.hpp` 内部禁用。

### 5.5 隐患五：本层不得触碰 `DataArray`

- 修正：签名只写 `std::span<const T>` 或 `strided_span<const T>`，两者都是 L1 自己的类型。
- 门禁：`grep -r "termchart/data/" include/termchart/math/` 与 `grep -r "DataArray" include/termchart/math/` 都必须为空。
- 附加约束：`sample_triangle`/`coverage`/`depth_grid` 的目标也只接受 `span<float>` + `(w,h)`，不接受任何“画布/位图/调色板”类型。

**为什么这一组不搬到 L06 或新建 L13。** 这一条被质疑过，结论是留在 L03，理由三条：

| 候选方案 | 问题 |
| --- | --- |
| 搬到 L06_raster | L06 的定义是“2D 图元 → 终端字符/位图”，输出是可见像素。把三角形采样与深度网格塞进去，L06 就变成“终端字符”与“软件 3D 渲染”两个头，且 `chart` 的 3D 子目录会单向依赖 `raster`，而 2D 子目录不依赖——同一层内两种出口形态 |
| 新建 L13 | `graph` 已占 13，改号会牵动 35 个模块的层号与全部文档 |
| 搬到 L14_render | 循环依赖：`render`(14) 依赖 `chart`(12)，`chart` 反过来依赖 `render` 立即成环 |

- 判据是**输出类型**，不是“听起来像不像图形学”：L03 输出标量网格（与 `field4`、`marching_cubes`、`contour2d` 同类），L06 输出终端字符/位图，L14 输出后端无关的场景合成。`sample_triangle` 恰好落在第一类。
- 若将来真要独立“软件渲染器”，正确做法是在 L06 之上**新增**一个装配层，把 L03 的采样器 + `chart` 的 `raster_target` 组合起来，而不是把采样器从 L03 抽走。

### 5.6 隐患六：`camera::project` 的两个现存缺陷

1. 每投影一个点都重算 `look_at` + `perspective` + 4×4 乘法；
2. `w <= 0` 直接返回 `visible=false`，跨近平面线段整条消失。

- 修正：`clip.hpp` 前置裁剪 + 矩阵缓存 + `project_batch`。修 bug，不是加功能，排在所有 3D 图种之前。

### 5.7 隐患七：同一能力域多实现会互相漂移

`bbox_tree`/`octree`/`kd_tree`/`quadtree`/`spatial_hash` 都能做邻域查询；四种等值面算法都能出等值面；`csg` 与 `sdf` 都能做布尔；`shape/boolean2d` 与 `spatial3d/csg` 都能做并交差。

- 修正：每个能力域定**一个默认实现**，其余标明用途与取舍，写进文件头：

| 能力 | 默认 | 其他用途 |
| --- | --- | --- |
| 邻域查询 | `bbox_tree`（静态三角面） | `octree` 体素/点云；`kd_tree` kNN；`quadtree` 二维聚合；`spatial_hash` 粒子 |
| 等值面 | `marching_tetrahedra` | `dual_contouring` 保特征；`surface_nets` 省内存；`marching_cubes` 只用于与外部结果对齐 |
| 布尔 | `csg`（网格） | `sdf` 平滑布尔（解析体）；`shape/boolean2d`（二维多边形），三者结果不保证一致 |
| 曲线拟合 | `bezier_fit` | `spline`（插值，不逼近）；`stats_fit`（回归） |

### 5.8 隐患八：查表与生成数据不许手写

正多胞体顶点边表、marching 查表、FFT 旋转因子、Sobol 方向数，都是“抄错一个数字，半年后才发现”的东西。

- 修正：全部由 `tools/gen_*.py` 生成到 `detail/`，随 `check_all` 的 `--check` 校验；生成器与表同一次提交。

### 5.9 隐患九：非连续 `DataArray` 根本转不成 `span`，而全量拷贝又会吃掉 Cache

数据层支持 strides 与广播，切片视图（隔列、转置、广播行）没有连续内存可指。硬转只能内部拷贝，“零拷贝”变成“静默拷贝”。

但“非连续就一律 `materialize`”是另一个极端：一份 `10^7` 元素的体数据拷贝就是 80 MB，比它造成的 Cache Miss 更贵；而**最内层步长为 1** 的带步长视图（行间跳、行内连）本来就 SIMD 友好，编译器的向量化只要内层下标是 `i*1` 就成立——步长乘法只在外层。

- 修正一：新增 `strided_span.hpp`（`{T* data; dims; strides; rank;}`，`strides` 可为负、可为零），作为跨层边界的唯一形态，并提供两个判定：

```cpp
constexpr bool contiguous()        const;  // 全连续，可零成本转 std::span
constexpr bool unit_innermost()    const;  // 最内层 stride == 1，热循环可直接原生迭代
```

- 修正二：**按最内层步长 + 算子密度分档，不按“连不连续”分档**：

| 输入形态 | 传什么 | 热路径怎么做 | 代价 |
| --- | --- | --- | --- |
| 全连续 | `std::span<const T>` | 直接迭代 | 零拷贝 |
| 最内层步长 1、外层任意 | `strided_span` | 外层算偏移，内层原生指针递增（可 SIMD） | 零拷贝 |
| 最内层步长 ≠ 1（隔列、转置） | `strided_span` | 逐点算子直接跑；**每元素代价 > 约 20 次运算的算子先 `materialize`** | 一次拷贝 |
| 广播（`stride == 0`） | `strided_span` | 只读算子直接跑（同一标量反复读，命中 L1）；写入语义一律拒绝 | 零拷贝 |
| 算法硬要求连续（FFT/卷积/重采样/等值面） | 显式 `materialize()` | 无法避免 | 一次拷贝 |

- 判定门槛给数字，不给感觉：`materialize` 的触发条件是 `bytes < max(8 MB, 输入体积的 1.5 倍)` **且** 每元素运算数大于阈值；否则宁可带步长直跑。这条阈值写成 `constexpr` 并配基准测试，不许各算法自己拍脑袋。
- `materialize()` 返回 `{buffer, bytes}`，调用方写入 `notes["copied_bytes"]` 并受 8.3 预算约束；超预算即失败。
- **禁止隐式转换**：`DataArray` 不提供到 `span` 的转换函数。
- 广播（`stride==0`）意味着同一元素被多次引用，所有只读算法必须容忍“输入元素重复”，不得假设两两不同；任何需要唯一性假设的算法（凸包、Delaunay、去重）必须显式拒绝广播输入。
- 禁止事项写死：热内层循环里不许出现 `stride * i` 的乘法（外层算基址、内层递增）；不许把 `strided_span` 的元素地址当连续数组传给 `memcpy`/SIMD intrinsic。

---

## 6. 落地黄金法则

1. **纯头文件 + inline**：90% 函数写在 `.hpp` 并 `inline`。只有查表加载与显式实例化保留 `.cpp`。
2. **几何运算走自由函数**：`cross`、`distance` 的先例；成员函数只保留逐分量运算。
3. **点/方向/法线三种变换分开**：点吃平移、方向不吃、法线走逆转置。
4. **网格与缓冲只持视图不持容器**：`span`/`strided_span`，容器由调用方给。
5. **4D 没有叉积**：两向量张成的平面，垂直补是另一个平面；求 4D 三角法向要解正交补。
6. **`Unit` 的二元通分不用于坐标运算**：通分是为量纲对齐，用在顶点上是语义错误且进热循环。
7. **投影代码不许 `static_cast` 糊 `double→int`**：写 `std::lround` 并断言范围。
8. **每个算法写清“失败长什么样”**：空输入、退化、超预算，返回必须写在文件头。
9. **默认实现唯一**（5.7）。
10. **生成物不手写**（5.8）。
11. **不产 `Color`**：明度/覆盖率/深度都是标量，配色属于 L12。这条守住，换调色板不会改坏光照。

---

## 7. 跨层依赖（修订后）

### 7.1 跨层方向

| 方向 | 说明 |
| --- | --- |
| L03 → 上层 | 无 |
| L04_data → L03 | `DataArray` 以 `Unit` 为元素，`Unit<4>` 偏特化是约束点（5.2） |
| L12_chart → L03 | 精确包含子头，禁 `math.hpp`；按 5.9 的分档规则交数据 |
| `matrix` → `spatial3d` | 禁止（`math/matrix>math/spatial3d`） |
| `geom` → `spatial3d` | 禁止（`math/geom>math/spatial3d`） |
| `spatial3d` → `spatial4d` | 禁止（`math/spatial3d>math/spatial4d`） |
| `numeric`/`shape` → `spatial3d` | 禁止。求根/积分/优化/二维图形只依赖 `scalar`/`vec`/`geom` |
| L06_raster → L03 | `raster` 层使用 `spatial3d/sample_triangle.hpp` 与 `coverage.hpp`，但**方向是 L06 依赖 L03**，反向禁止 |

### 7.2 层内子模块顺序（本层自己的“内部层号”）

`check_layers` 只管到模块粒度，13 个子模块之间的顺序此前没写死，这是最容易在三个月后长成蜘蛛网的地方。现按“序号小者可被序号大者 include，反向一律禁止”钉死：

| 号 | 子模块 | 可依赖 |
| --- | --- | --- |
| 0 | `scalar/` | 仅标准库 |
| 1 | `vec/` | 0 |
| 2 | `matrix/` | 0–1 |
| 3 | `geom/`、`signal/` | 0–2 |
| 4 | `numeric/`、`shape/`、`stats/`、`interpolate/`、`random/` | 0–3（`shape` 不依赖 `numeric`） |
| 5 | `mesh/` | 0–4 |
| 6 | `spatial3d/` | 0–5 |
| 7 | `spatial4d/` | 0–6 |

- 五条反例，出现即视为设计错误：

| 反例 | 后果 |
| --- | --- |
| `geom/` include `spatial3d/` | 几何原语依赖三维语义，二维用户被迫拖入整套 3D |
| `shape/` include `mesh/` 或 `spatial3d/` | 二维图形反向依赖三维，`shape` 再也无法单独被排版层使用 |
| `numeric/` include `spatial3d/` | 数值方法依赖具体形体，`ransac` 无法复用于二维拟合 |
| `mesh/` include `spatial3d/` | 网格依赖相机与视锥，`mesh_io` 也会被拖进投影代码 |
| `spatial4d/` 被任何 0–6 号 include | 4D 变成全局负担 |

- 门禁：`check_layers.py` 增加 `--submodule-order` 模式，按 `#include "termchart/math/<子模块>/…"` 的**首个** `math/` 段判序；`shape/detail/` 与 `spatial3d/detail/` 只允许同子模块 include。

---

## 8. 安全与健壮性（强制）

### 8.1 数值安全

| 项 | 规定 |
| --- | --- |
| NaN / Inf | 入口 `sanitize(span)`，检出即失败并给首个越界索引，不静默传播 |
| 坐标量级 | `|x| > 1e7` 视为错误；非规格化数在累加前归零 |
| 累加 | 超过 1e6 项用 Kahan 补偿求和 |
| 除零 | 一律 `safe_div`，返回 0 并计数进 `notes` |
| 窄化 | 唯一入口 `saturate_cast`，禁裸 `static_cast` |
| 比较 | 浮点相等走 `approx_eq`（相对+绝对双阈值） |

### 8.2 索引与溢出

| 项 | 规定 |
| --- | --- |
| 索引类型 | 面/边索引统一 `uint32_t`；顶点数超 `2^32-1` 构造失败 |
| 尺寸乘法 | `n*m*k` 走 `checked_mul`，溢出即失败，不 `wrap` |
| 越界 | 公开 API 校验 `span` 长度与 `dims` 乘积一致 |
| 有向体积 | 4-单形体积符号必须保留，方向错会导致法向全反且不报错 |

### 8.3 资源预算

| 算法 | 预算 | 超界行为 |
| --- | --- | --- |
| `marching_*` | 输出顶点 ≤ 2×10^6 | `BudgetExceeded` + 建议降采样倍数 |
| `delaunay3d`/`delaunay4` | 点数 ≤ 2×10^5 / 5×10^4 | 失败并建议先简化 |
| `bbox_tree` | 节点 ≤ 4×10^6 | 退回 `octree` 或按节点上限截断 |
| `sample_triangle` | 目标网格 ≤ 400×200 子像素 | 失败并建议降低逻辑分辨率 |
| `mesh_spectral` | 顶点 ≤ 5×10^4 | 失败并建议先简化 |
| `param_map` | 顶点 ≤ 5×10^4，外接边界环 ≤ 1 条 | 多边界环直接失败（暂不支持多环展开） |
| `volume_grid` | 体素总数 ≤ 1.6×10^7（`checked_mul` 校验） | 失败并建议先降采样 2× |
| `shadow_map` | 深度图 ≤ 1024² | 降到 512² 并记 `notes` |

### 8.4 失败策略

1. 不抛异常，返回 `Expected<T, Error>`；错误码集中在 `core`。
2. 强异常安全：失败不改入参，输出只在成功路径写入。
3. 失败可诊断：`Error` 带 `phase`（build/solve/emit）与计数。
4. 绝不静默降级：任何为跑完而降低精度的行为写进 `notes`。

### 8.5 确定性与线程安全

| 项 | 规定 |
| --- | --- |
| 确定性 | 稳定排序；哈希遍历顺序不进结果；随机必须显式 `seed` |
| 并行 | 默认单线程；分块并行必须与串行逐位一致（只做独立分块，不做原子累加） |
| 重入 | 无全局可变状态；查表只读 |
| 无 UB | 不用 `reinterpret_cast` 取分量、不越界 `span`、不 UB 右移负数 |

### 8.6 浮点确定性与编译选项白名单

golden 快照要逐字节比，就必须先保证“同一份源码 + 同一份数据 = 同一批字节”。**浮点本身不保证跨平台，这是硬件与编译器的合同，不是库能修的**，所以只能限制变量：

| 项 | 规定 |
| --- | --- |
| 禁止的编译选项 | `-ffast-math`、`-Ofast`、`-funsafe-math-optimizations`、`-fassociative-math`；命中即 CI 失败（`guardrails` 查 `CMakeCache.txt`） |
| FMA 收缩 | 发布构建固定 `-ffp-contract=off`（GCC/Clang）；MSVC 用 `/fp:precise`。**收缩会让同一表达式在 ARM 与 x86 上差 1 ulp** |
| x87 | 32 位 x86 禁 `-mfpmath=387`，一律 SSE2 起 |
| 超越函数 | `sin/cos/exp/pow` 的末位在 libm 之间不同 → **golden 比对前先量化**（见下） |
| 子像素坐标 | 走 `scalar/fixed_point.hpp`（16.16）；深度键用定点归一化到 `[0, 65535]` 的整数 |
| golden 容忍度 | 允许的量化：子像素坐标 ±0、深度 ±1 LSB、明度 ±1 级；**只对量化后的值断言**，不对浮点断言 |
| 长表达式 | 求和顺序固定（按索引升序），禁编译器重排（`-ffp-contract=off` 之外再加 `-fno-tree-vectorize` 仅用于 golden 目标） |

- 一条判据：**凡是会进 golden 的量，必须是整数或定点**；浮点只允许存在于“内部中间量”。这条比任何 ULP 讨论都管用。

### 8.7 接口契约（前置条件与不变量）

| 项 | 规定 |
| --- | --- |
| 前置条件 | 用 C++20 `[[expects:]]` 风格注释 + `assert` 双写；发布构建去掉 `assert`，但**参数校验（长度、dims 乘积、有限性）必须保留** |
| 长度一致性 | 所有 `span` 入参在入口校验 `size() == 期望`，不匹配即失败，不按最小长度截断 |
| 不变量断言 | `Unit` 布局、半边结构邻接自洽、深度网格尺寸一致，走 `static_assert` 或 `debug_assert` |
| 所有权 | 全部输入只读、全部输出由调用方给缓冲；本层**不返回内部指针** |
| 生命周期 | 返回的视图（`strided_span`/`volume_grid`）不延长底层数组寿命，文件头注明“调用方保证” |
| 版本化 | 布局属于 ABI：`Unit`/`Mat4` 的 `sizeof`/`alignof` 变更即 major；C-ABI 桥接层加 `static_assert` 与版本宏 |

---

## 9. 算法与复杂度

| 算法 | 落点 | 方法 | 复杂度 | 默认 |
| --- | --- | --- | --- | --- |
| 凸包 3D / 4D | `convex_hull` / `hull4` | 增量法 | O(n log n) / O(n²) | ✔ |
| Delaunay 3D / 4D | `delaunay3d` / `delaunay4` | Bowyer-Watson | O(n^1.33) / O(n²) | ✔ |
| 三角化 | `triangulate` | 耳切 | O(n²) | ✔ |
| 简化 | `mesh_simplify` | QEM 边折叠 | O(n log n) | ✔ |
| 重网格 | `remesh` | 分裂/塌缩 + 松弛 | O(n·k) | ✔ |
| 细分 | `subdivision` | Catmull-Clark / Loop | O(4^k·n) | ✔ |
| 实体布尔 | `csg` | BSP 分类 + 缝合 | O((n+m) log(n+m)) | ✔ |
| 等值面 | `marching_tetrahedra` | 6 四面体/立方体 | O(cells) | ✔ |
| 对偶等值面 | `dual_contouring` | Hermite + QEF | O(cells) | — |
| 距离场 | `fast_marching` | 堆 + 迎风离散 | O(n log n) | ✔ |
| 水平集 | `level_set` | 迎风差分 + 重初始化 | O(n·steps) | ✔ |
| BVH | `bbox_tree` | SAH 自顶向下 | 构建 O(n log n)，查询 O(log n) | ✔ |
| 点云配准 | `point_cloud` | 点到面 ICP | O(n·iters·log n) | ✔ |
| 谱分析 | `mesh_spectral` | Lanczos/Arnoldi | O(n·k²) | ✔ |
| 稀疏求解 | `sparse` | CG + Jacobi | O(nnz·√κ) | ✔ |
| 薄 SVD | `matrix_solve` | 单边 Jacobi | O(m·n²) | ✔ |
| RANSAC | `ransac` | 采样子集 + 内点计数 | O(iters·n) | ✔ |
| 离散采样 | `sample_triangle` | 半平面 + 重心 | O(面·覆盖子像素) | ✔ |
| 覆盖率 | `coverage` | 4×/8× 离散 + 面积估计 | O(子像素) | ✔ |
| 阴影 | `shadow_map` | 深度图 + PCF | O(面 + 采样·9) | ✔ |
| 曲线拟合 | `bezier_fit` | Schneider | O(n) 每段 | ✔ |
| 折线简化 | `polyline_simplify` | Douglas-Peucker | O(n log n) | ✔ |
| 多边形布尔 | `boolean2d` | 扫描线 + 绕数 | O((n+m) log(n+m)) | ✔ |
| 等值线 | `contour2d` | marching squares | O(cells) | ✔ |
| 4D 等值面 | `marching4` | 5-胞逐 4-单形 | O(cells·5) | ✔ |
| 4D 切片 | `slice` | 4-单形与超平面求交 | O(cells) | ✔ |
| SO(4) 分解 | `so4` | 双四元数 / 特征分解 | O(1) | ✔ |
| 半边构建 | `half_edge` | 边表 → 半边环 | O(n) | ✔ |
| UV 展开 | `param_map` | 调和映射 + CG | O(nnz·√κ) | ✔ |
| 2D 凸包 / 外接矩形 | `convex2d` | 单调链 + 旋转卡壳 | O(n log n) | ✔ |
| 体数据采样 | `volume_grid` | 三线性 + 各向异性 spacing | O(1) 每点 | ✔ |
| 2D 凸包（包围圆） | `convex2d` | Welzl | 期望 O(n) | ✔ |

---

## 10. 测试与门禁

### 10.1 每个头一个测试源

`tests/unit/math/{spatial3d,spatial4d,shape,numeric}/test_<名>.cpp`，共 61 + 20 + 12 + 8 = **101** 个新文件。

### 10.2 不变量清单

| 不变量 | 断言 |
| --- | --- |
| 旋转保长 | `\|R·v\| == \|v\|`，相对误差 ≤ 1e-12 |
| 正交性 | `R·Rᵀ == I`；4D 逐平面 + 双旋转各一次 |
| 透视端点 | `(0,0,near)`/`(0,0,far)` 精确落 −1/+1 |
| 裁剪安全 | 结果无 `w ≤ 0`、无 NaN，拓扑一致 |
| 欧拉示性数 | 8-cell：`V−E+F−C = 0`；闭合等值面 `V−E+F = 2` |
| 双旋转周期 | `double_rotation(a,b)` 施加 `2π` 回单位阵 |
| SO(4) 往返 | `exp(log(R))` 与原 `R` 差 ≤ 1e-12 |
| 采样一致 | 同一三角形，`sample_triangle` 的覆盖位图与解析覆盖率差 ≤ 1 子像素；MSAA 4× 的覆盖面积单调收敛 |
| 步长分档 | 同一矩阵的连续视图与带步长视图（最内层步长 1）走同一算子，结果逐位相等；广播输入下只读算子结果等于手工展开 |
| 深度测试规则 | `less` 严格，同深度保留先写者；`depth_write=false` 不改变缓冲 |
| 布尔守恒 | `V(A∪B)+V(A∩B) = V(A)+V(B)`，误差 ≤ 1e-9 |
| 2D 布尔面积 | `area(A∪B)+area(A∩B) = area(A)+area(B)` |
| 等值面一致性 | 同一 SDF 下 `marching_tetrahedra` 与 `dual_contouring` 包围盒差 ≤ 1 体素 |
| 4D/3D 交叉验证 | `marching4` 对“沿 w 常量场”精确退化为 3D 结果 |
| 索引安全 | 构造 `2^33` 面索引 → 失败而非截断 |
| 失败不改入参 | 所有失败路径后输入 span 逐字节不变 |
| 半边自洽 | 每条半边 `twin(twin(h))==h`、`next` 成环闭合；非流形输入被**检出**而不是被静默修 |
| UV 无翻转 | `param_map` 返回的翻转三角形计数为 0；有洞网格允许边界固定失败但必须显式报告 |
| 体数据各向异性 | `dx≠dy≠dz` 时沿三轴的采样值与解析值差 ≤ 1e-12；降采样 2× 后体积守恒（相对误差 ≤ 1e-9） |
| 定点往返 | `fixed_point` 对 `[-2^15, 2^15)` 内所有 16.16 值往返无损失；深度键定点化单调不减 |
| 2D 外接矩形 | 最小面积外接矩形面积 ≤ 任意顶点对齐矩形的面积；旋转卡壳结果与暴力枚举一致 |

### 10.3 fuzz 目标（新增 11 个）

| 目标 | 喂什么 |
| --- | --- |
| `fuzz_hull` | 共面、共线、重复点、1e300 坐标 |
| `fuzz_marching` | 空场、全等值、NaN 格、极端 dims（1×1×N） |
| `fuzz_sample3d` | 退化三角形、超长条、负面积、目标网格越界、最内层步长 0 |
| `fuzz_coverage` | 顶点落在子像素中心、半覆盖、零宽 |
| `fuzz_slice4` | 退化 4-单形、超平面过顶点、`w` 恒定 |
| `fuzz_bvh` | 零面积面、自交网格、超深层次 |
| `fuzz_polytope` | 生成表被截断/多一行 |
| `fuzz_shape` | 自交多边形、零长折线、重复相邻点、极端圆角半径 |
| `fuzz_proj3d` | 零长向量、视线与投影面平行、NaN |
| `fuzz_half_edge` | 非流形边（3 面共享）、孤立顶点、开口边界、自环 |
| `fuzz_volume` | `spacing=0`、dims 乘积溢出、单轴 dim=1、跨边界采样 |

### 10.4 验收口径

`check_all` 全绿 + `ctest` 全绿 + 全量重编 0 warning + `single_include` 无 diff + 101 个新测试源 + 11 个新 fuzz 自检 + `--submodule-order` 门禁通过 + `-ffp-contract=off` 生效校验通过。

---

## 11. 修订记录

| 项 | 原设计 | 修订后 | 依据 |
| --- | --- | --- | --- |
| `math3d`/`math4d` 归属 | 独立模块，层号 3 | 并入 `math`，成为 `spatial3d/`、`spatial4d/` | 1 |
| 子模块数 | 9 | 13（+`spatial3d`/`spatial4d`/`numeric`/`shape`） | 2 |
| `math3d/vec3.hpp`、`math4d/vec4.hpp` | 手写几何向量 | 删除，收敛到 `Unit` | 5.1 |
| `Unit<4,Scalar>` | 无偏特化；曾拟访问器，后拟匿名 union | `data[4]` 唯一真值（标准合规、无 UB、无扩展依赖）+ 全维度统一自由函数 `x(v)/y(v)/z(v)/w(v)`，2/3 维保留 `.x/.y/.z` 成员 | 5.2 |
| `extern template` | 仅 2/3 维 | 补 4 维 | 5.2 |
| 重复项 | `aabb`/`plane`/`ray`/`polygon`/`mat3`/`mat4`/`normals`/`simplify` 拟新建 | 取消新建，扩展现有 `geom`/`matrix`/`mesh` | 2.2 |
| `spatial3d` 头数 | 3 | 61（新增离散采样/着色 9、索引 11、拓扑实体 10、场与体 8、分析 6） | 3.3–3.9 |
| 采样器命名与归属 | `raster.hpp`/`depth_target.hpp`（渲染词汇，曾被质疑越界） | 改名 `sample_triangle.hpp`/`depth_grid.hpp`，契约收窄为“几何→标量网格”；**不搬到 L06/L13/L14**，理由见 5.5 | 3.8、5.5 |
| `shape/` | 不存在 | 12 个文件（描边/布尔/填充/折线/等值线/2D 凸包 + 内部扫描线内核） | 3.11 |
| `hatch.hpp` | 落在 `shape/`，易被误认为样式代码 | 保留但契约收紧：只输出线段集合，输入只有多边形+角度+间距+相位，不接收也不返回任何字符/颜色/图案名 | 3.11 |
| `numeric/` | 不存在 | 8 个文件（含 `matrix_solve`/`pca`/`ransac`） | 3.12 |
| 命名空间 | 未明确 | `math::spatial3d/spatial4d/shape/numeric` | 5.4 |
| `DataArray` 边界 | 未明确 | 禁碰；`span`/`strided_span` 二选一；grep 双门禁 | 5.5 |
| 非连续输入 | “入口一次转 span”；后一度改为“非连续就 materialize” | `strided_span` + `contiguous()`/`unit_innermost()` 判定；按**最内层步长 + 算子密度**分四档，只有最内层步长 ≠ 1 且算子重时才拷贝；拷贝记账 | 5.9 |
| 同类多实现 | 未规定 | 能力域唯一默认实现 + 用途对照表 | 5.7 |
| `camera::project` | 逐点重算、`w<=0` 丢线 | 矩阵缓存 + `project_batch` + 前置裁剪 | 5.6 |
| 安全 | 未成文 | 第 8 节：数值/索引/预算/失败/确定性 | 8 |
| **浮点确定性** | 未成文 | 8.6：禁 `-ffast-math`/`-Ofast`、固定 `-ffp-contract=off`、进 golden 的量必须定点或整数 | 8.6 |
| **接口契约** | 未成文 | 8.7：前置条件、长度校验、所有权、生命周期、布局版本化 | 8.7 |
| **层内顺序** | 只约束到模块粒度 | 7.2：13 个子模块 0–7 序号 + 5 条反例 + `--submodule-order` 门禁 | 7.2 |
| **删除项** | `vec_swizzle`、三份扫描线内核 | 删 `vec_swizzle`（并入 `vec_utils`）；扫描线内核抽到 `shape/detail/scanline_core` | 2.2 |
| **新增项** | — | `scalar/fixed_point`、`spatial3d/half_edge`、`volume_grid`、`param_map`、`shape/convex2d` | 2.3 |
| 复杂度 | 未记录 | 第 9 节：34 条 | 9 |
| 查表数据 | 未明确 | `gen_*.py` → `detail/`，禁手写 | 5.8 |

> （注：部分内容由豆包 AI 生成）