# L12_chart 图表层结构文档（3D/4D 全量扩充修订版）

> 修订要点：`chart3d`/`chart4d` 并入本层；3D 图种 2 → 44、4D 图种 1 → 24，另加 20 个支撑件；命名靠命名空间而非改类名；可见性以子像素深度缓冲为主、画家算法保底；消隐默认关闭且必须 run-length + 偏移 + 迟滞；数据边界按最内层步长分档；新增六大图种的执行顺序细节、逐位确定性与交互安全。4D 深度雾删除，复用 3D 的。

---

## 1. 层定位

L12 是**把数学结果变成 `Scene` 的层**。它知道“折线”“曲面”“等值面”“超曲面”“地形”是什么，L03 不知道；它不知道“像素”“ANSI”“SVG 路径”是什么，L14/L16 才知道。

边界约束：本层唯一合法出口是 `scene::Scene`(L4) 的 2D 指令。**不允许为 3D/4D 新开直通 `canvas`(L10) 的旁路**——一旦开，SVG/PNG/HTML 三个后端就要各自再实现一遍（5.2）。

合并前，3D/4D 是挂在 L12 的两个独立模块（4 + 2 个文件）。三者层号完全相同（都是 12），合并对 `check_layers` 判定零影响，是纯组织动作；换来的是同层约束可以细化到目录级。

扩充取向：3D 侧补齐**统计、场、体、视效、模型、比较**六族，4D 侧补齐**投影、切片、拓扑、组合、统计**五族；并把“渲染目标装配”“交互与动画”两件横切的事独立成节，因为它们决定了几十个图种能不能共用一套管线。

该层内部按图种族划分为 **11 个子目录**，图种注册走 `registry.hpp`（键名规则见 3.7）。

---

## 2. 目录树

```text
L12_chart/
├── chart.hpp                    # 图种基类与公共上下文
├── context.hpp / dataset.hpp    # 绘图上下文、数据集适配（DataArray 入口）
├── series.hpp                   # 系列抽象：一条数据 → 一组图元
├── registry.hpp                 # 图种注册表（键名 = 点分维度标签）
├── hit_region.hpp               # 命中区域（交互用）
├── animation.hpp / scene_animation.hpp / scene_sink.hpp
├── sparkline.hpp                # 迷你趋势线
│
├── cartesian/                   # 直角坐标：折线/柱状/散点/面积/阶梯
├── polar/                       # 极坐标：饼/环/雷达/玫瑰
├── statistical/                 # 箱线/小提琴/直方/热力
├── financial/                   # K线/成交量
├── flow/                        # 桑基/和弦
├── hierarchical/                # 树图/旭日/矩形树
├── geo/                         # 地理投影/轨迹
├── indicator/                   # 仪表/子弹图
├── text/                        # 词云/表格图
│
├── spatial3d/                   # 三维（原 chart3d）（57）
│   ├── common.hpp               # shade(t)→Color + make_camera 自动取景
│   ├── projector.hpp            # 3D→2D：矩阵一次建、点批量投
│   ├── zbuffer.hpp              # 子像素深度缓冲（2×4 盲文栅格），可见性主路径
│   ├── raster_target.hpp        # 渲染目标装配：深度 + 覆盖率 + 属性 + 图层
│   ├── axis.hpp                 # 三轴 + 刻度 + 地面网格 + 包围盒框
│   ├── legend.hpp               # 维值色标 + 图例
│   ├── label.hpp                # 3D 标签避让（按深度分层）
│   ├── billboard.hpp            # 面向视点的精灵
│   ├── fog.hpp                  # 深度雾（3D/4D 共用，4D 传 w 作深度键）
│   ├── depth_sort.hpp           # 画家算法（保底路径）
│   ├── camera_path.hpp          # 相机关键帧路径
│   ├── scene3d.hpp              # 3D 场景容器：图层、合成顺序、缓冲复用
│   ├── clipbox.hpp              # 剖切盒：六面裁剪 + 截面封盖
│   ├── scatter.hpp / trajectory.hpp
│   ├── wire.hpp / tube.hpp
│   ├── surface.hpp / surface_param.hpp / terrain.hpp / mesh.hpp
│   ├── band.hpp / ribbon.hpp / waterfall.hpp
│   ├── bar.hpp / stem.hpp / box.hpp / violin.hpp / histogram3.hpp
│   ├── polar3.hpp               # 径向三维柱 / 玫瑰曲面（极坐标 + 高度）
│   ├── hist_surface.hpp         # 双变量密度曲面（2D 分箱 → 曲面）
│   ├── tree_map3.hpp            # 三维矩形树（面积 = 占比，高度 = 值）
│   ├── contour.hpp / isosurface_view.hpp / implicit.hpp / iso_stack.hpp
│   ├── voxel_view.hpp / volume_view.hpp / slice_view.hpp / lic.hpp / density3.hpp
│   ├── quiver.hpp / stream.hpp / glyph.hpp / hedgehog.hpp / particle.hpp
│   ├── vector_surface.hpp       # 曲面上的切向矢量（曲面 × 场）
│   ├── stream_surface.hpp       # 曲面上的测地流线
│   ├── ribbon_sankey.hpp        # 三维桑基带（层次流，带厚度与扭曲）
│   ├── hlr.hpp                  # 隐藏线（默认关闭）：深测 + run-length + 偏移 + 迟滞
│   ├── exploded.hpp / ghost.hpp / ghost_trail.hpp / compare3.hpp
│   ├── annotation.hpp / error_bar.hpp / compass.hpp
│
└── spatial4d/                   # 四维（原 chart4d）（31）
    ├── projector.hpp            # 4D→3D→2D 两段投影
    ├── zbuffer4.hpp             # 4D 分层深度缓冲（按 w 分桶）
    ├── depth.hpp                # 4D 深度键（w 分层 + z 排序）
    ├── cell_shade.hpp           # 4D 单元着色
    ├── legend.hpp               # 第 4 维色标
    ├── rotation_anim.hpp        # 6 平面旋转驱动（默认 double_rotation）
    ├── scene4d.hpp              # 4D 场景容器
    ├── wire.hpp / cloud.hpp / trajectory.hpp / bubble4.hpp
    ├── hypersurface.hpp / slice_view.hpp / isovolume.hpp / contour4.hpp
    ├── volume4.hpp              # 4D 体渲染（沿 w 的光线累积）
    ├── polytope_view.hpp / schlegel.hpp / hull_view.hpp / lattice.hpp
    ├── hyperplane_arrangement.hpp  # 超平面分割的 4D 胞腔呈现
    ├── so4_orbit.hpp            # SO(4) 旋转族：同一形体沿双旋转的轨道族
    ├── montage.hpp / density.hpp / pairplot4.hpp
    ├── quiver.hpp / stream.hpp / interference4.hpp
    ├── parallel.hpp / spherechart.hpp / hopf_view.hpp
```

### 2.1 迁入条目

```text
原 chart3d/
├── common.hpp    → spatial3d/common.hpp
├── projector.hpp → spatial3d/projector.hpp
├── scatter.hpp   → spatial3d/scatter.hpp     （路径变，文件名与类名都不变）
└── surface.hpp   → spatial3d/surface.hpp

原 chart4d/
├── projector4d.hpp → spatial4d/projector.hpp （去 4d 后缀，靠命名空间区分）
└── wire.hpp        → spatial4d/wire.hpp
```

### 2.2 规模

| 项 | 合并前 | 合并后 |
| --- | --- | --- |
| 子目录数 | 9 + 2 | 11 |
| 3D 图种 / 支撑件 | 2 / 2 | 44 / 13 |
| 4D 图种 / 支撑件 | 1 / 1 | 24 / 7 |
| 头文件数 | 约 70 + 6 | 约 70 + 88 |
| 全库图种数 | 87 | 152（+65：3D +42、4D +23）；原文 155（+68）为算术笔误，2026-12-12 按两张图种表实点修正 |

---

## 3. 模块明细

### 3.1 既有 9 个子目录（一览，不动）

| 子目录 | 职责 |
| --- | --- |
| `cartesian/` | 折线、柱状、散点、面积、阶梯 |
| `polar/` | 饼、环、雷达、玫瑰 |
| `statistical/` | 箱线、小提琴、直方、热力 |
| `financial/` | K 线、成交量 |
| `flow/` | 桑基、和弦 |
| `hierarchical/` | 树图、旭日、矩形树 |
| `geo/` | 地理投影、轨迹 |
| `indicator/` | 仪表、子弹图 |
| `text/` | 词云、表格图 |

### 3.2 spatial3d/ 支撑件（13）

| 文件 | 职责 |
| --- | --- |
| `common.hpp` | `shade(t)→Color` 深度着色、`make_camera()`（`near/far` 按包围盒算，5.6） |
| `projector.hpp` | 3D→2D：矩阵一次建、点批量投；产出 `Scene` 的唯一通道 |
| `zbuffer.hpp` | 子像素深度缓冲 `(2·cols)×(4·rows)`，`float` 深度 + 图元 id；可见性主路径（5.5） |
| `raster_target.hpp` | 渲染目标装配：把 `math::spatial3d::sample_triangle`/`coverage`/`depth_grid` 拼成一套可复用目标（深度、覆盖率、属性、图层），图种只往里灌三角形 |
| `axis.hpp` | 三轴、刻度、地面网格、包围盒框（刻度走 `scale`(L3)） |
| `legend.hpp` | 维值色标 + 图例（色表复用 `color/colormap`） |
| `label.hpp` | 3D 标签避让：按深度分层，遮挡优先于避让 |
| `billboard.hpp` | 面向视点的精灵：点、标签、图标恒朝向相机 |
| `fog.hpp` | 深度雾：线性/指数衰减 |
| `depth_sort.hpp` | 画家算法：面心 z 排序、背面剔除（保底路径） |
| `camera_path.hpp` | 相机关键帧：位置线性、朝向 `slerp` |
| `scene3d.hpp` | 3D 场景容器：图层、合成顺序、缓冲按需分配与复用 |
| `clipbox.hpp` | 剖切盒：六面裁剪 + 截面封盖 |

### 3.3 spatial3d/ 图种（44）

| 文件 | 族 | 职责 | 输入 |
| --- | --- | --- | --- |
| `scatter.hpp` | 点 | 三维散点 / 点云（大小编码第 4 列） | `DataArray` |
| `trajectory.hpp` | 点 | 轨迹：位置 + 时间渐变 + 尾迹衰减 | `DataArray` |
| `particle.hpp` | 点 | 粒子云：逐帧位置 + 速度着色 + 拖尾长度 | `DataArray` |
| `wire.hpp` | 线 | 线框曲面 / 网格线 | `DataArray` |
| `tube.hpp` | 线 | 管状/带状：沿曲线扫掠截面 | `DataArray` |
| `ribbon.hpp` | 面 | 流带 / 时间带（两条边界张成） | `DataArray` |
| `surface.hpp` | 面 | `z=f(x,y)` 曲面 + 底部等高投影 | `DataArray` |
| `surface_param.hpp` | 面 | 参数曲面 `(u,v)→(x,y,z)`，闭合/开边、法线可选 | `DataArray` |
| `terrain.hpp` | 面 | 地形：高度场 + 分层设色 + 光照 + 等高线叠加 | `DataArray` |
| `mesh.hpp` | 面 | 三角网格绘制 | `DataArray` |
| `band.hpp` | 面 | 置信带 / 误差带（上下界张成） | `DataArray` |
| `waterfall.hpp` | 面 | 瀑布图：等距错位的一列剖面 | `DataArray` |
| `bar.hpp` | 统计 | 三维柱：基座+侧面+顶面 | `DataArray` |
| `stem.hpp` | 统计 | 三维针状 | `DataArray` |
| `box.hpp` | 统计 | 三维箱线：四分位盒 + 须 + 离群点 | `DataArray` |
| `violin.hpp` | 统计 | 三维小提琴：核密度轮廓 | `DataArray` |
| `histogram3.hpp` | 统计 | 3D 直方/体素柱阵（分箱 + 高度） | `DataArray` |
| `error_bar.hpp` | 统计 | 三维误差棒（三向轴 + 帽） | `DataArray` |
| `density3.hpp` | 统计 | 3D 核密度体（KDE → 体数据） | `DataArray` |
| `hist_surface.hpp` | 统计 | 双变量密度曲面：2D 分箱 → 高度即频数，底面投等高阴影 | `DataArray` |
| `polar3.hpp` | 统计 | 径向三维柱 / 玫瑰曲面：极坐标 (θ,r) + 高度 | `DataArray` |
| `tree_map3.hpp` | 统计 | 三维矩形树：面积 = 占比、高度 = 值，父子层级用高度带区分 | `DataArray` |
| `contour.hpp` | 体 | 切片等值线 + 吊帘 | `DataArray` |
| `iso_stack.hpp` | 体 | 嵌套等值面堆叠（等值面族按阈值分层，外壳半透明） | `DataArray` |
| `isosurface_view.hpp` | 体 | 等值面呈现（网格来自 `math::marching_*`） | `DataArray` |
| `implicit.hpp` | 体 | 隐式曲面 `F(x,y,z)=0` 直接求面（SDF 路径） | 函数/体 |
| `voxel_view.hpp` | 体 | 体素：半块 / 密度字符两路 | `DataArray` |
| `volume_view.hpp` | 体 | 体渲染：emission-absorption 前向累积 | `DataArray` |
| `slice_view.hpp` | 体 | 三向切片（axial/coronal/sagittal） | `DataArray` |
| `lic.hpp` | 体 | 线积分卷积切片（矢量场纹理化） | `DataArray` |
| `quiver.hpp` | 场 | 矢量场箭头（长度/颜色双编码） | `DataArray` |
| `stream.hpp` | 场 | 流线 / 流带（RK4 积分） | `DataArray` |
| `glyph.hpp` | 场 | 张量字形（超二次曲面/椭球，按特征值定形） | `DataArray` |
| `hedgehog.hpp` | 场 | 刺猬图：逐点短刺 | `DataArray` |
| `vector_surface.hpp` | 场 | 曲面上的切向矢量：把 3D 场投影到曲面切平面后再画箭头 | `DataArray` |
| `stream_surface.hpp` | 场 | 曲面测地流线：在曲面上做切向积分（每步投影回曲面） | `DataArray` |
| `ribbon_sankey.hpp` | 场 | 三维桑基带：层次流，带宽 = 流量，带体带扭曲与明暗 | `DataArray` |
| `hlr.hpp` | 视效 | 隐藏线（**默认关闭**）：复用 `zbuffer` 做逐点可见性，run-length 合并成子线段输出，配深度偏移与迟滞（5.8） | 网格 + `zbuffer` |
| `exploded.hpp` | 视效 | 爆炸视图：沿部件质心外推 + 引导线 | 网格 + 部件标签 |
| `ghost.hpp` | 视效 | 幽灵参照：半透明背景轮廓/对照层 | 网格 |
| `ghost_trail.hpp` | 视效 | 残影/多重曝光：历史 N 帧按衰减叠加，用于看形变轨迹 | 多帧网格 |
| `compare3.hpp` | 视效 | 多曲面错位对比（小倍数 + 共享坐标） | `DataArray` |
| `annotation.hpp` | 视效 | 3D 标注：引线、气泡、局部放大 | — |
| `compass.hpp` | 视效 | 朝向罗盘 / 轴指示器（视点变换的角标） | — |

### 3.4 spatial4d/ 支撑件（7）

| 文件 | 职责 |
| --- | --- |
| `projector.hpp` | 4D→3D→2D 两段投影；两段各自可换（透视/正交/斜投影） |
| `zbuffer4.hpp` | 4D 分层深度缓冲：按 `w` 分桶，桶内做 `z` 测试 |
| `depth.hpp` | 4D 深度键：先按 `w` 分层，层内按 `z`；供排序保底路径 |
| `cell_shade.hpp` | 4D 单元着色：`w` 距离 + 面法线 → 明度 |
| `legend.hpp` | 第 4 维色标与刻度 |
| `rotation_anim.hpp` | 6 平面旋转驱动；默认 `double_rotation` |
| `scene4d.hpp` | 4D 场景容器 → 交给 `projector` |

> 4D 深度雾**不单列文件**：直接复用 `spatial3d/fog.hpp`，把 `w` 距离当深度键传入。上一版拟新建 `spatial4d/fog.hpp`，属于同一个函数写两遍，已删。

### 3.5 spatial4d/ 图种（24）

| 文件 | 族 | 职责 | 输入 |
| --- | --- | --- | --- |
| `wire.hpp` | 投影 | 4D 线框 | — |
| `cloud.hpp` | 投影 | 4D 点云（`w`→颜色或大小） | `DataArray` |
| `bubble4.hpp` | 投影 | 4D 气泡：`xyz` 定位、尺寸与颜色各编一列 | `DataArray` |
| `trajectory.hpp` | 投影 | 4D 轨迹（`w` 作时间轴） | `DataArray` |
| `hypersurface.hpp` | 投影 | `w=f(x,y,z)` 超曲面：切片族 + 时间轴展开 | `DataArray` |
| `slice_view.hpp` | 切片 | 4D 切片 → 3D 呈现（几何来自 `math::slice`） | `DataArray` |
| `isovolume.hpp` | 切片 | 4D 等值体呈现（几何来自 `math::marching4`） | `DataArray` |
| `polytope_view.hpp` | 拓扑 | 正多胞体线框（8/16/24/120/600-cell） | `detail/` 生成表 |
| `schlegel.hpp` | 拓扑 | 施莱格尔图：投到 3D 内部的对称呈现 | 生成表 |
| `hull_view.hpp` | 拓扑 | 4D 凸包呈现 | `DataArray` |
| `hyperplane_arrangement.hpp` | 拓扑 | 超平面分割的 4D 胞腔呈现（4D Voronoi 的可视化前置） | `DataArray` |
| `volume4.hpp` | 体 | 4D 体渲染：沿 `w` 的光线累积（`w` 当深度方向，3D 屏幕当投影面） | `DataArray` |
| `contour4.hpp` | 体 | 4D 等值体的切片轮廓族（等值 × 切片两层遍历） | `DataArray` |
| `lattice.hpp` | 组合 | 4D 点阵 / 超立方网格（`w` 层错位堆叠） | — |
| `montage.hpp` | 组合 | 切片矩阵墙（`w` 序列排成网格小图） | `DataArray` |
| `density.hpp` | 组合 | 4D 密度投影（沿 `w` 求和/取最大） | `DataArray` |
| `pairplot4.hpp` | 组合 | 4D 成对散点矩阵（6 对投影的小多图） | `DataArray` |
| `quiver.hpp` | 场 | 4D 矢量场（`w` 分量编码长度修正） | `DataArray` |
| `stream.hpp` | 场 | 4D 流线（4D 积分后投影） | `DataArray` |
| `interference4.hpp` | 场 | 4D 波干涉（相位场切片 + 强度着色） | `DataArray` |
| `parallel.hpp` | 统计 | 真·四轴平行坐标（4 条轴 + 折线束） | `DataArray` |
| `spherechart.hpp` | 统计 | 超球面片参数化（`S³` 上的函数分布） | `DataArray` |
| `hopf_view.hpp` | 统计 | Hopf 纤维化视图（`S³→S²` 的纤维族，4D 结构的招牌呈现） | `DataArray` |
| `so4_orbit.hpp` | 统计 | SO(4) 轨道族：同一形体沿双旋转的 N 个位姿同时呈现（看旋转自由度结构） | `DataArray` + `so4_sampling` |

### 3.6 交互与动画

3D/4D 的“能看”有一半靠动。这部分不属于任何单一图种，单列：

| 需求 | 落点 | 约束 |
| --- | --- | --- |
| 轨道相机（拖拽旋转/滚轮缩放/平移） | `math::spatial3d::camera_controller`（纯函数）+ `interaction/spatial/orbit.hpp`（事件） | `chart` 不依赖 `interaction`；本层只提供纯状态推进 |
| 相机关键帧动画 | `camera_path.hpp` | 位置线性、朝向 `slerp`；匀速需按弧长重参数化 |
| 4D 旋转动画 | `spatial4d/rotation_anim.hpp` | 默认走 `double_rotation`（XY 与 ZW 同转），单平面转只作特例 |
| 曲面形变动画 | 逐帧重建 `surface`/`mesh` 顶点，缓冲区复用 | 帧间顶点数不变时只更新位置，不重建拓扑 |
| 切片扫掠 | `slice_view` / `slice4_view` 的 `w`/`z` 扫描 | 扫掠步数受预算约束（8.2） |
| 逐帧差分输出 | `scene_animation`（既有）+ 深度缓冲复用 | 缓冲按 `(w,h)` 缓存，尺寸不变则不清零重分配 |

### 3.7 命名规则：靠命名空间，不靠改类名

上一版为防撞名把 `Scatter` 改成 `Scatter3`，是错的：类名在 `chart::cartesian` 与 `chart::spatial3d` 两个命名空间里本来就不冲突；加数字后缀是拿 C 的平铺命名去解决 C++ 命名空间已解决的问题，而且不可扩展（将来 3.5 维怎么办）。

| 项 | 规则 |
| --- | --- |
| 命名空间 | `termchart::chart::spatial3d`、`termchart::chart::spatial4d`（与 `chart::cartesian` 平级） |
| 类名 | **不加维度后缀**：`Scatter`、`Surface`、`Wire`、`Bar`、`Box` 按原样 |
| 文件名 | 短名；同名文件在不同目录是正常的，路径即消歧 |
| 例外 | `scene3d`/`scene4d`（`scene` 是 L4 模块名）、`zbuffer4`、`compare3`、`density3`、`histogram3`、`bubble4`、`pairplot4`、`interference4`、`hopf_view` 保留区分后缀 |
| 注册键 | 点分维度标签：`"scatter.3d"`、`"wire.4d"`；将来 3.5 维是 `"scatter.3.5d"`，**C++ 名字永不膨胀** |
| 调用点 | 禁止 `using namespace`；写全限定或局部 `using` |

真正的静默风险只有两条：**include guard 撞车**（复制粘贴的 `ifndef` 会在 `single_include` 拼装时静默丢代码，须含完整相对路径并做唯一性门禁）、**注册键撞车**（运行期才暴露，冲突即断言失败）。

### 3.8 图种选型（防止 56 个新图种互相踩）

| 视觉意图 | 默认图种 | 其他选项与条件 |
| --- | --- | --- |
| 一张曲面 | `surface` | 网格数据 → `mesh`；`(u,v)` 参数化 → `surface_param`；带上下界 → `band`；随时间展开 → `ribbon` |
| 地形/高度场 | `terrain` | 只要线 → `wire`；要看分层 → `terrain` 的分层设色 |
| 分布对比 | `box` | 要看形状 → `violin`；单点 → `stem`；堆积 → `bar`；三维分箱 → `histogram3` |
| 看数据内部 | `slice_view` | 限定观察范围 → `clipbox`；矢量场 → `lic`；等值 → `isosurface_view`；解析式 → `implicit` |
| 矢量场 | `quiver` | 连续结构 → `stream`；张量 → `glyph`；只看方向 → `hedgehog` |
| 多组对比 | `compare3` | 参照层 → `ghost`；拆解结构 → `exploded` |
| 4D 全貌 | `hypersurface` | 序列对比 → `montage`；结构之美 → `hopf_view`/`schlegel`；统计关系 → `parallel`/`pairplot4` |
| 层次与流 | `ribbon_sankey` / `tree_map3` | 只看流量 → `ribbon_sankey`；只看占比 → `tree_map3`；三维柱状错觉要避免时改用 2D `hierarchical/` |
| 曲面 × 场 | `vector_surface` / `stream_surface` | 只看方向分布 → `vector_surface`；要看流动结构 → `stream_surface`；体内部场 → `quiver`/`stream` |

### 3.9 六个最难图种的算法细节

这一节写“实现时到底按什么顺序做”，因为顺序错了视觉就对不了，而且不是参数能救的。

**`terrain`（地形）** — 四层叠加，顺序不能换：

1. 高度场 $\to$ 规则网格顶点（`math::volume_grid` 若不是规则网格先重采样）；
2. 每顶点法向取邻域差分，光照 $L=\max(0,\hat n\cdot \hat l)$，加半球环境项；
3. **分层设色与光照相乘**（不是相加）：先按高度取色带，再乘明度，否则低处会被照得比高处亮，地形读不出来；
4. 等高线最后画，且**必须走 `polygon_offset`** 加深度偏移，否则等高线与面共面，会出一半一半的闪烁；
5. 底面投影可选，只画不参与深度写入（`.depth_write=false`）。

**`volume_view`（体渲染）** — 前向累积，三点必须钉死：

1. 每条视线按固定步长前进，**采样点必须与体素格对齐**（用半格偏移，避免全部落在格心之间的同一相位）；
2. 累积用 emission-absorption 离散形式 $C \leftarrow C + (1-\alpha)T\cdot c$，$T\leftarrow T(1-\alpha)$，**次序不能反**，反了就变成“后面前面”；
3. 提前终止：$T < 0.01$ 即停；步数上限写进 `notes`，不许静默减步；
4. 采样用三线性（`volume_grid`），**不用最近邻**——最近邻在终端低分辨率下会出明显的层状条纹。

**`lic`（线积分卷积）** — 三步，缺一步就是噪声图：

1. 生成与切片同尺寸的白噪声（`random::sobol` 打散，不用伪随机，否则出低频斑块）；
2. 沿矢量场正负各积分 $L/2$ 步，核用 Hanning 窗，**每步都要在噪声图上双线性取样**（最近邻会让流线断续）；
3. 归一化到 $[0,1]$ 后按场强调制对比度，强场区域对比度高、弱场区域趋灰——这一步是“能看出流线”的关键。

**`stream`（流线）** — 种子与终止同样重要：

1. 种子分布：均匀网格（默认）/ 按场强加权 / 沿入口面；
2. 积分用 RK4，步长按局部场强自适应（$h \propto 1/\max(|v|,\epsilon)$），**不按固定步长**——固定步长在强场区会跨过结构；
3. 终止条件四条：出界、场强低于阈值、步数上限、**回环检测**（进入已访问格即停，防无限绕圈）；
4. 每条流线的顶点按弧长重采样后再交给 `tube`，否则管子粗细会随积分步长抖动。

**`exploded`（爆炸视图）** — 三个量决定好不好看：

1. 拆分方向：部件质心相对整体质心的方向，**投影到主导轴上离散化**（不要用原始方向，否则部件会朝随机方向散开）；
2. 位移量：按部件包围盒尺寸归一，保证大件移得远、小件移得近，视觉上才“均匀”；
3. 引导线：从原位到新位画虚线（`shape/stroke` 的虚线相位），且**只画到部件表面**，不穿进去。

**`hopf_view`（Hopf 纤维化）** — 4D 里最出片的一个，也是唯一必须依赖 `math::spatial4d::hopf` 的：

1. 取 $S^3\subset\mathbb{R}^4$ 上一族基点的 Hopf 纤维（每个纤维是一个圆周），参数化由 `hopf.hpp` 给；
2. 先 4D$\to$3D 用**球极投影**（不是透视：透视会把 $S^3$ 投影成有界但极度扭曲的形体，球极投影保角，纤维仍是圆）；
3. 3D$\to$2D 再走常规 `projector`；
4. 着色按纤维的基点纬度（同一纤维同色），深度走 `zbuffer`；
5. 动画只转一个平面（ZW），因为双旋转会让纤维族互相穿插，视觉上变成一团。

**两条通行规则**：凡是“多层叠加”的图种（`terrain`/`iso_stack`/`volume_view`），**层序 = 数据序 = 绘制序**，三者必须一致；凡是“逐帧动画”的图种，**几何拓扑不变时只更新顶点位置**，不要每帧重建索引。

---

## 4. 能力索引

| 能力域 | 对应文件 |
| --- | --- |
| 渲染目标与可见性 | `spatial3d/raster_target.hpp`、`zbuffer.hpp`、`depth_sort.hpp`、`hlr.hpp`、`spatial4d/zbuffer4.hpp`、`depth.hpp` |
| 着色与氛围 | `spatial3d/common.hpp`、`fog.hpp`（4D 共用）、`spatial4d/cell_shade.hpp` |
| 投影 | `spatial3d/projector.hpp`、`spatial4d/projector.hpp` |
| 轴/图例/标签 | `spatial3d/axis.hpp`、`legend.hpp`、`label.hpp`、`billboard.hpp`、`annotation.hpp`、`compass.hpp`、`spatial4d/legend.hpp` |
| 场景与剖切 | `spatial3d/scene3d.hpp`、`clipbox.hpp`、`spatial4d/scene4d.hpp` |
| 点与轨迹 | `spatial3d/scatter.hpp`、`trajectory.hpp`、`particle.hpp`、`spatial4d/cloud.hpp`、`bubble4.hpp`、`trajectory.hpp` |
| 线与管 | `spatial3d/wire.hpp`、`tube.hpp`、`ribbon.hpp`、`spatial4d/wire.hpp` |
| 面与曲面 | `spatial3d/surface.hpp`、`surface_param.hpp`、`terrain.hpp`、`mesh.hpp`、`band.hpp`、`waterfall.hpp`、`spatial4d/hypersurface.hpp` |
| 统计图种 | `spatial3d/bar.hpp`、`stem.hpp`、`box.hpp`、`violin.hpp`、`histogram3.hpp`、`hist_surface.hpp`、`polar3.hpp`、`tree_map3.hpp`、`error_bar.hpp`、`density3.hpp`、`spatial4d/parallel.hpp`、`spherechart.hpp`、`pairplot4.hpp`、`so4_orbit.hpp` |
| 体与切片 | `spatial3d/voxel_view.hpp`、`volume_view.hpp`、`slice_view.hpp`、`isosurface_view.hpp`、`iso_stack.hpp`、`implicit.hpp`、`contour.hpp`、`lic.hpp`、`spatial4d/slice_view.hpp`、`isovolume.hpp`、`contour4.hpp`、`volume4.hpp` |
| 场与矢量 | `spatial3d/quiver.hpp`、`stream.hpp`、`glyph.hpp`、`hedgehog.hpp`、`vector_surface.hpp`、`stream_surface.hpp`、`ribbon_sankey.hpp`、`spatial4d/quiver.hpp`、`stream.hpp`、`interference4.hpp` |
| 视效 | `spatial3d/hlr.hpp`、`exploded.hpp`、`ghost.hpp`、`ghost_trail.hpp`、`compare3.hpp`、`camera_path.hpp`、`spatial4d/rotation_anim.hpp` |
| 4D 拓扑与组合 | `spatial4d/polytope_view.hpp`、`schlegel.hpp`、`hull_view.hpp`、`hyperplane_arrangement.hpp`、`lattice.hpp`、`montage.hpp`、`density.hpp`、`hopf_view.hpp` |

---

## 5. 架构评审与强制修正

以下 8 项必须在动土前焊死。

### 5.1 隐患一：guard 与注册键撞车是静默错误

`single_include` 把所有头拼进同一 TU。类名跨命名空间不冲突，所以“改类名防撞”是伪需求；真正会静默出错的只有 guard 与字符串注册键。

- 修正：guard 含完整相对路径并做唯一性门禁；注册键带维度标签，冲突即断言失败；类名保持原名（3.7）。

### 5.2 隐患二：3D/4D 图种不许 fork IR

一旦为 3D 新开直通 `canvas` 的旁路，`backend` 的三个出口就要各自再实现一遍。

- 修正：唯一合法出口是“投影 → 栅格化 → 裁成 2D 多边形 → 塞进 `Scene`”。`scene` 里也不加 3D 指令；唯一候选是 `FillDensity`（单色终端下明度要有地方落），若加，三个后端必须同时实现。

### 5.3 隐患三：本层允许 `DataArray`，但不许把它传下去

- 修正：入口按分档规则交数据（连续 → `span`；带步长/广播 → `math::strided_span`；算法要求连续 → 显式 `materialize` 并记 `notes["copied_bytes"]`），之后进纯几何管线；算法本体留在 L03。`isosurface_view`、4D `slice_view`、`isovolume`、`implicit` **只做着色、排序、投影**。
- **没有** `DataArray → span` 的隐式转换：非连续切片根本转不出 `span`（见 math 文档 5.9）。

### 5.4 隐患四：同层依赖

- 修正：`spatial4d/` 只许 include `spatial3d/common.hpp`、`projector.hpp`、`zbuffer.hpp`；`FORBIDDEN_EDGES`：`chart/cartesian>chart/spatial3d`。

### 5.5 隐患五：画家算法对相交面必错，不能当主路径

两条旧判断都要撤：

1. 画家算法只能正确处理**互不穿插**的多边形。两个交错的曲面无论怎么排 z 都必错，且随视角闪烁——终端没有深度测试，无法自愈。
2. “盲文分辨率太低，深度缓冲没意义”站不住：一格是 `2×4` 子像素，`200×50` 终端对应 `400×200 = 8 万` 个子像素，`float` 深度缓冲只有 **320 KB**，每帧 8 万次测试。这是 1990 年代显卡的量级。

- 修正：可见性两级，**深度缓冲是主路径**：

| 场景 | 路径 | 理由 |
| --- | --- | --- |
| 不透明面/体（`surface`/`mesh`/`voxel`/`volume`/`bar`/`box`/`terrain`…） | `zbuffer` 子像素深度测试 | 相交面天然正确，无排序成本 |
| 半透明/需后向前混合 | `depth_sort` 排序 + 深度只测不写 | 混合本身要求顺序，深度缓冲替代不了 |
| 超预算或退化 | `depth_sort` 保底 | 逐子像素成本高时才退回，并记 `notes` |

- 栅格化顺序：不透明面写 `zbuffer` → 线/点/文字深度测试叠加 → 半透明层按排序混合。
- `zbuffer` 由 `scene3d`/`raster_target` 持有并按图层需要分配（线框图层可不分配，见 5.8）。

### 5.6 隐患六：取景倍数与体渲染步数是“假参数”

- 修正：`near/far` 按数据实际包围盒算；体渲染给步数上限，步数不足写 `notes`，不许静默降画质。

### 5.7 隐患七：56 个新图种会把“图种唯一性”冲垮

- 修正：每个视觉意图定一个推荐图种（3.8 的表），其余在 `docs/reference/chart_selection.md` 里标“何时用我”，并在 `notes` 中互相引用。

### 5.8 隐患八：`hlr` 既要扔掉几何求交，又不能变成“虚线马赛克”

`O(s·f)` 的几何求交在终端分辨率下 ROI 极低，必须扔掉；但“逐点子像素深测”会掉进另一个坑：一条线段经步进采样后，遮挡边界附近的样本会因深度精度与采样相位而**逐个翻转**，输出就成盐胡椒噪声——不是消隐线，是马赛克。

三件事必须同时做，缺一件都会碎：

| 措施 | 做法 | 解决什么 |
| --- | --- | --- |
| **run-length 合并** | 采样后不逐子像素出图元，而是把连续的可见样本合并成**一条子线段**再交给 `Scene` | 断成点的根源。输出单位是“段”，不是“像素” |
| **深度偏移** | 画线前对深度加 `epsilon`（复用 `math::spatial3d::polygon_offset`），偏移量按 `near/far` 与 `w` 自适应 | 线与面共面/近共面时的 z-fighting |
| **迟滞（hysteresis）** | 遮挡状态翻转要求连续 `k=2` 个样本一致，单点翻转视为噪声 | 边界处的盐胡椒闪烁 |

- 采样步长与线段 slope 绑定：水平/垂直线段按 1 子像素步进；斜率大时按主方向步进（等价于 Bresenham），避免长线被过度采样。
- `O(s·f)` → `O(s·L)`，`L` 为线段穿过的子像素数。
- 图层规则：`scene3d::add_layer({.depth_test, .depth_write})` 两个布尔量表达全部组合，不再有“hlr 独占图层”的特例。
- **默认不启用**：线框默认走 `{depth_test = true, depth_write = false}`（不做消隐，视觉干净、无噪声）；`hlr` 是显式打开的选项，只在“确实要消隐线框”时开，且必开迟滞。
- 也不采用“画实线 + 画家算法剔除”的替代方案：`depth_sort` 对相交面必错，用它做消隐只是把马赛克换成穿模。

---

## 6. 落地黄金法则

1. **支撑件先于图种**：`raster_target`、`zbuffer`、`axis`、`legend`、`scene3d` 先落地，后面每个图种才能共用一套管线。
2. **一个图种 = 一个文件 = 一个类**；类名不加维度后缀；注册键带维度标签。
3. **入口按分档交数据**（`span`/`strided_span`/`materialize` 记账）。
4. **视觉参数不进 L03**：`shade()` 是“深度→颜色”（审美），L03 的明度是“法向+光→标量”（物理），不许合并。
5. **3D 标签避让自带一份**：2D 的 `label_avoid` 套到投影后的 3D 标签上会“避让后指向错误的点”。
6. **每个图种配一份 golden**：可见性错误、相交面穿透只能靠快照抓。
7. **退化输入返回空 `Scene` + 一条 `notes`，不抛异常**。
8. **新图种先写“它不做什么”**：`isosurface_view` 不算法、4D `slice_view` 不切片、`hlr` 不求交也不逐子像素出图元、`volume_view` 不排序、`implicit` 不建全局体。
9. **缓冲复用**：尺寸不变的帧之间不清零重分配（`raster_target` 负责），动画才跑得动。
10. **填充样式归本层，几何归 L03**：剖面线/点阵的**角度、间距、相位、用哪个字符**是 `style{}`，随图种走；线段几何由 `math::shape::hatch` 算。L03 不接收也不返回任何字符或颜色，因此换字符、换配色、导 SVG 都不需要动数学库。

---

## 7. 跨层依赖（修订后）

| 方向 | 说明 |
| --- | --- |
| L12 → L03 | 精确包含 `math/spatial3d/*`、`spatial4d/*`、`shape/*`、`mesh/*`、`strided_span.hpp`；禁 `math.hpp` |
| L12 → L04 | 允许 `DataArray`；按分档规则交出（5.3） |
| L12 → L10/L11 | 允许 `canvas`、`layout`；`axis`/`legend`/`label` 暂不进 `layout` |
| L12 → L06 | 允许调用 `raster`? **不允许**：位图导出走 `backend`(L16)，本层不出像素 |
| L15_interaction → L12 | 3D 轨道交互由 `interaction/spatial/orbit.hpp` 消费 `math::spatial3d::camera_controller`，`chart` 不依赖 `interaction` |
| `spatial4d` → `spatial3d` | 仅 `common`/`projector`/`zbuffer` |
| `cartesian` → `spatial3d` | 禁止（`chart/cartesian>chart/spatial3d`） |
| L16_backend / L22_gui | 零改动：所有图仍产出 `Scene` |

---

## 8. 安全与健壮性（强制）

### 8.1 输入校验（每个图种入口必做）

| 项 | 规定 |
| --- | --- |
| 列数与类型 | 与图种声明不一致 → 立即失败，不猜 |
| 非连续性 | 按分档规则判定；**禁止**把带步长视图按连续内存读（会读到错列） |
| 空数据 | 0 行 → 空 `Scene` + `notes["empty"]`，不抛 |
| 非有限值 | 含 NaN/Inf → 整行剔除 + 计数进 `notes` |
| 重复点/共线 | 不报错，但退化面必须剔除（否则深度测试与排序结果不稳定） |
| 坐标量级 | `|x| > 1e7` 视为错误 |

### 8.2 格数与内存预算

| 图种 | 预算 | 超界行为 |
| --- | --- | --- |
| 投影类（点/线/面） | 图元 ≤ 2×10^5 | 抽稀 + `notes["decimated"]` |
| `raster_target`（含 `zbuffer`） | 子像素 ≤ 400×200；深度 + id + 覆盖 ≤ 2 MB | 降低逻辑分辨率或退回 `depth_sort` |
| `volume_view` | 采样 ≤ 10^7 | 降步数并报告实际步数 |
| `voxel_view` / `histogram3` | 体素 ≤ 10^5 | 按块合并 |
| `surface`/`mesh`/`terrain` | 面数 ≤ 10^5 | 先 `math::mesh_simplify` 再画 |
| `particle` / `stream` | 粒子/种子 × 步数 ≤ 10^6 | 减少种子并报告 |
| `montage`（4D） | 小图数 × 小图格数 ≤ 10^5 格 | 减少小图或缩略 |
| `hlr`（默认关闭） | 线段 ≤ 5×10^4，`O(s·L)`；迟滞 `k=2`，子线段数 ≤ 4×线段数 | 超界先简化网格，不降级为几何求交 |
| `stream` / `stream_surface` | 种子 × 步数 ≤ 10^6，单条 ≤ 2000 步 | 减种子/步数并报告 |
| `ribbon_sankey` | 链路 ≤ 500，每条截面节点 ≤ 64 | 合并占比 < 0.5% 的小链路并标注 |
| `ghost_trail` | 帧数 ≤ 8 | 等间隔抽帧并报告实际帧号 |
| `iso_stack` / `contour4` | 阈值层数 ≤ 16，层 × 体素 ≤ 10^6 | 减少层数并报告 |
| `volume4` | 沿 `w` 采样 ≤ 512 | 降低 `w` 分辨率并报告 |

### 8.3 失败策略

1. 不抛异常，返回空 `Scene` + `notes`。
2. 部分失败可呈现，但必须写清丢弃了多少。
3. 强异常安全：失败不改入参，不留半成品 `Scene`。
4. 绝不静默降级：精度/分辨率/步数的任何让步都进 `notes`；拷贝字节数进 `notes["copied_bytes"]`。
5. 可见性降级可观测：`notes["visibility"] = "painter"` 时用户应知道相交面可能不正确。

### 8.4 确定性与可复现

| 项 | 规定 |
| --- | --- |
| 深度测试 | 严格 `less`（同深度保留先写入者），不依赖浮点相等 |
| 排序 | 稳定排序；面心 z 相同时按插入序 |
| 抖动 | 抗锯齿/采样抖动必须显式 `seed`（复用 `math::random::sobol`） |
| 图层 | `add_layer` 顺序决定合成顺序，不依赖哈希遍历 |
| golden | 每图种一份 ANSI 快照；同 seed 必逐字节一致 |

### 8.5 逐位确定性（golden 的前提）

| 项 | 规定 |
| --- | --- |
| 子像素坐标 | 投影后立刻量化到定点（`math::scalar::fixed_point`，16.16），之后不再用浮点比较 |
| 深度键 | 归一化到 `[0,65535]` 的整数再比较，浮点深度只作为中间量 |
| 明度分级 | `shade()` 输出量化到整数级（默认 24 级），不许把连续浮点直接映射到字符 |
| 求和顺序 | 光栅化/累积的累加顺序按索引升序固定，禁并行原子累加 |
| 编译选项 | 沿用 L03 的白名单：禁 `-ffast-math`/`-Ofast`，固定 `-ffp-contract=off` |
| 平台差异 | 只对量化后的值断言；差异出现在量化之前即视为 bug，不当作“浮点误差”放过 |

### 8.6 交互与动画的安全边界

3D/4D 会长期跑在动画循环里，这类 bug 不会崩，只会让画面鬼畜：

| 项 | 规定 |
| --- | --- |
| 相机退化 | 视点与目标重合、`up` 与视线平行、`fovy→0`：一律夹到最小安全值并在 `notes` 标记，不产出 NaN 矩阵 |
| 角度累积 | 轨道角用 `wrap_angle` 归一到 $[-\pi,\pi)$，防长时间旋转后精度流失 |
| 时间输入 | 时间戳倒流、跳变 > 1 帧：钳制后照常出帧，不产生负步长或超大位移 |
| 帧间状态 | 缓冲区按 `(w,h)` 缓存；尺寸变化时整块重建并清空，不复用旧尺寸的残留深度 |
| 交互命中 | 命中测试走 `pick`(3D) 与 `hit_region`(2D) 两套，**不许混用**：3D 命中必须带深度，否则前后两个点会同时被选中 |

---

## 9. 图种与成本

| 图种 | 主要成本 | 量级 | 关键依赖 |
| --- | --- | --- | --- |
| `scatter`/`trajectory`/`particle` | 投影 + 深度测试 | O(n) | `zbuffer` |
| `wire`/`mesh`/`surface`/`surface_param`/`terrain` | 栅格化 + 深度测试 | O(面·覆盖子像素) | `raster_target` |
| `tube`/`ribbon` | 扫掠截面 | O(n·m) | `geom/spline` |
| `band`/`waterfall` | 双曲面 + 缝合 | O(rc) | `mesh_prim` |
| `bar`/`stem`/`box`/`violin`/`error_bar` | 多面 + KDE | O(n + b·n) | `stats_histogram` |
| `histogram3`/`density3` | 分箱 / KDE 体 | O(n + cells) | `stats` |
| `contour` | marching squares × 层 | O(cells·layers) | `shape/contour2d` |
| `isosurface_view` | 只栅格化 | O(f) | `math::marching_*` |
| `implicit` | SDF 求面 | O(cells) | `spatial3d/sdf` |
| `volume_view` | 光线累积 | O(子像素·steps) | `signal_convolve` |
| `voxel_view` | 面剔除 | O(voxels) | `octree` |
| `slice_view` | 三平面采样 | O(rc) | `interp_2d` |
| `lic` | 卷积核逐像素积分 | O(子像素·L·k) | `ode` |
| `quiver`/`hedgehog` | 箭头几何 | O(n) | `zbuffer` |
| `stream`（3D/4D） | RK4 积分 | O(seeds·steps) | `ode` |
| `glyph` | 超二次曲面网格 | O(n·m²) | `mesh_prim` |
| `hlr` | 线段逐点深度测试 | O(s·L) | `zbuffer` |
| `exploded`/`ghost`/`compare3` | 位移 + 复制 | O(parts·面) | `convex_hull` |
| 4D `slice_view`/`isovolume` | 切片 / 等值面 | O(cells) / O(cells·5) | `math::slice`/`marching4` |
| `polytope_view`/`schlegel`/`hopf_view` | 顶点表 + 投影 | O(V+E) | `polytope`/`hopf` |
| `montage`/`pairplot4` | 小图矩阵 | O(k·rc) | `slice_view` |
| `parallel`/`spherechart` | 折线束 / 球面参数化 | O(n·4) / O(n) | `shape/stroke` |
| `polar3` | 极坐标 → 柱体 | O(n) | `raster_target` |
| `hist_surface` | 2D 分箱 + 曲面 | O(n + r·c) | `stats_histogram` |
| `tree_map3` | 递归划分 + 柱高 | O(n log n) | `hierarchical` 的划分器 |
| `iso_stack` | 多阈值等值面 | O(levels·cells) | `marching_*` |
| `vector_surface`/`stream_surface` | 切向投影 / 曲面积分 | O(n) / O(seeds·steps) | `tangent_space`、`ode` |
| `ribbon_sankey` | 层次带几何 + 扭曲 | O(links·segments) | `geom/spline` |
| `ghost_trail` | 多帧叠加 | O(frames·面) | `raster_target` |
| 4D `volume4` | 沿 `w` 光线累积 | O(子像素·steps) | `field4` |
| 4D `contour4` | 等值 × 切片双层遍历 | O(levels·slices·cells) | `marching4` |
| 4D `hyperplane_arrangement`/`so4_orbit` | 胞腔 / 旋转族 | O(cells²) / O(samples·V) | `delaunay4`、`so4_sampling` |

---

## 10. 测试与门禁

### 10.1 三层测试

| 层 | 内容 |
| --- | --- |
| 图种单测 | `tests/unit/chart/spatial3d/test_chart3d_expansion.cpp`、`tests/unit/chart/spatial4d/test_chart4d_expansion.cpp`，配 `fixtures.hpp`（44 + 24 个图种样例）；断言“`Scene` 非空 + 两次调用逐字节一致 + notes 一致 + 坐标有限 + 深度缓冲/图层/hlr/相机退化不变量”，不断言像素。原文「88 个单测文件」落地时改为 fixture 驱动的两份源文件，覆盖面不减 |
| golden 快照 | `tests/golden/spatial3d/*.txt`（57）+ `spatial4d/*.txt`（31），共 **88** 份（golden 实际后缀为 `.txt`，原文 `.ansi` 笔误） |
| 跨后端 | 同一 `Scene` 走 ansi/SVG/PNG，几何点数一致 |

### 10.2 图种级不变量

| 不变量 | 断言 |
| --- | --- |
| 包围盒收敛 | 所有顶点落在 `plot_rect` 内（留 1 格边距） |
| **相交面正确** | 两个正交穿插平面：深度缓冲的“前表面子像素比例”与解析值一致（画家算法必错、深度缓冲必对的判定用例） |
| 退化不崩 | 空数据、单点、共线、全 NaN → 空 `Scene` + `notes`，不抛 |
| 图层独立 | `depth_write=false` 不影响其他图层深度结果 |
| 轴刻度自洽 | 落在 `scale3` 域内，相邻差恒定（对数轴除外） |
| 4D 投影链一致 | `project4d→project3d` 与直接复合逐点一致 |
| 等值面闭合 | 每条边被恰好两面共享（除边界） |
| 消隐单调 | 同一像素列，`hlr` 保留段的深度单调不减 |
| 动画稳定 | 同 seed 下逐帧输出可复现，且缓冲区尺寸不变时无重新分配 |
| 预算可观测 | 任何降级情形 `notes` 必有对应键 |
| 逐位确定性 | 同平台同 seed 两次运行输出逐字节相同；量化前出现平台差异即判 bug |
| 层序一致 | `terrain`/`iso_stack`/`volume_view`：层序 = 数据序 = 绘制序（打乱任一项必须导致断言失败） |
| 体素对齐 | `volume_view` 采样点相对体素格有半格偏移（不是全部落在格心） |
| 流线终止 | `stream` 在闭合场中必在步数上限内终止（回环检测生效） |
| 4D 投影退化 | `contour4`/`volume4` 对“沿 w 常量场”精确退化为对应 3D 结果 |
| 交互不混用 | 3D 场景的命中结果必带深度键；同一屏幕位置的两点可按深度区分 |

### 10.3 fuzz 目标（新增 9 个）

| 目标 | 喂什么 |
| --- | --- |
| `fuzz_chart3d_data` | 空列、错列数、NaN、1e300、单行、带步长视图 |
| `fuzz_chart3d_geom` | 退化三角形、零长度线、超长条、共面重叠 |
| `fuzz_zbuffer` | 同深度面片、边界子像素、超长条裁剪 |
| `fuzz_volume` | 极端 dims、全零密度、体素越界、步数上限、各向异性 spacing |
| `fuzz_slice4` | 退化 4-单形、超平面过顶点、`w` 恒定 |
| `fuzz_camera3d` | 视点与目标重合、up 与视线平行、`fovy` 极端 |
| `fuzz_chart4d_anim` | 旋转角极大/极小、帧序号跳变、时间倒流 |
| `fuzz_flow` | 零场、闭合环路、单点奇点、场强 1e30 |
| `fuzz_layer` | 图层组合穷举（depth_test/depth_write 四态 × 半透明序） |

### 10.4 验收口径

`check_all` 全绿 + `ctest` 全绿 + 全量重编 0 warning + `single_include` 无 diff + 88 个新测试源 + 88 份 golden + 9 个新 fuzz 自检 + 相交面正确性用例通过 + 层序/体素对齐/流线终止三条不变量通过。

---

## 11. 修订记录

| 项 | 原设计 | 修订后 | 依据 |
| --- | --- | --- | --- |
| `chart3d`/`chart4d` 归属 | 独立模块，层号 12 | 并入 `chart`，成为 `spatial3d/`、`spatial4d/` | 1 |
| 子目录数 | 9 | 11 | 2 |
| 3D 图种 | 2 | 44 | 3.3 |
| 4D 图种 | 1 | 24 | 3.5 |
| 支撑件 | 2 | 20（3D 13 + 4D 7） | 3.2、3.4 |
| 全库图种数 | 87 | 155 | 2.2 |
| 类名 | `Scatter3`/`Surface3`（加数字防撞） | 原名 `Scatter`/`Surface`/`Wire`，靠命名空间区分；注册键 `"scatter.3d"` | 3.7 |
| 静默风险定位 | “类名撞车 → multiple definition” | 跨命名空间不冲突；真风险是 guard 与注册键撞车 | 5.1 |
| 可见性主路径 | 画家算法为终稿，明确“不做 z-buffer” | 子像素深度缓冲为主（400×200 / 320 KB）；画家算法退为半透明与超预算保底 | 5.5 |
| `hlr` 算法 | 线段-面几何求交 `O(s·f)`，独占图层 | 复用 `zbuffer` 逐点深度测试 `O(s·L)`；图层用两个布尔量表达 | 5.8 |
| `hlr` 输出形态 | 逐子像素可见点 | run-length 合并成**子线段** + 深度偏移 + 迟滞 `k=2`；**默认关闭**，线框默认不消隐 | 5.8 |
| 填充样式归属 | 未规定（`hatch` 在 L03 曾被质疑越界） | 几何留 `math::shape::hatch`（只出线段），角度/间距/相位/字符归本层 `style{}` | 6.10 |
| 采样器依赖 | `math::raster`／`depth_target` | `math::sample_triangle`／`depth_grid`（契约收窄为标量网格） | 3.2 |
| 数据边界 | “入口一次转 span” | 分档：`span`/`strided_span`/显式 `materialize` 记账；禁隐式转换 | 5.3 |
| 渲染目标 | 分散在各图种 | 抽出 `raster_target` 统一装配，支持缓冲复用（动画前提） | 3.6、6.9 |
| 图种选型 | 未规定 | 每个视觉意图定唯一推荐图种（3.8 表） | 5.7 |
| 交互与动画 | 散落 | 单列 3.6 节，明确纯函数 + 事件分离、默认双旋转 | 3.6 |
| 安全 | 未成文 | 第 8 节：输入校验、格数/内存预算、失败策略、确定性 | 8 |
| **逐位确定性** | 只在 L03 写了原则 | 8.5：子像素与深度键定点化、明度分级、求和顺序固定、平台差异不得当成浮点误差 | 8.5 |
| **交互安全** | 未成文 | 8.6：相机退化夹值、角度归一、时间倒流、帧间缓冲重建、3D 命中必须带深度 | 8.6 |
| **删除项** | `spatial4d/fog.hpp` 另写一份 | 删除，复用 `spatial3d/fog.hpp`（4D 传 `w` 作深度键），4D 支撑件 8→7 | 3.4 |
| **新增图种（3D 8 个）** | — | `polar3`、`hist_surface`、`tree_map3`、`iso_stack`、`vector_surface`、`stream_surface`、`ribbon_sankey`、`ghost_trail` | 3.3 |
| **新增图种（4D 4 个）** | — | `contour4`、`volume4`、`hyperplane_arrangement`、`so4_orbit` | 3.5 |
| **算法细节** | 只到“职责”粒度 | 新增 3.9 节：`terrain`/`volume_view`/`lic`/`stream`/`exploded`/`hopf_view` 六个图种的执行顺序与不可交换的步骤 | 3.9 |
| 成本 | 未记录 | 第 9 节：32 条 | 9 |

> （注：部分内容由豆包 AI 生成）