# 3D / 4D：math 与 chart 子模块的结构落点

本文是 `docs/design/planning/math层_合并与扩充(3).md` 与 `docs/design/planning/chart层_合并与扩充(3).md` 两份规划的**落地对照表**：
规划结构点 → 真实文件，并写明投影缝的抽象方式与仍未做的档位。层号与依赖边以
`cmake/TermchartModules.cmake` 为准，实现以源码为准；本文只用于核对"该查哪些点"，不把规划当现状。

## 1. 合并结果：一级模块 35 → 31

3D/4D 原先各占一个一级模块（`math3d=3`、`math4d=3`、`chart3d=12`、`chart4d=12`）。它们没有
任何跨层新语义，只是 `math` / `chart` 的**向量/矩阵/投影**与**绘图器**分支，独立成模块的唯一后果是
`camera` 与 `vec` 各存两份、层号表多四条边。2026-12-12 起改为子模块：

| 旧一级模块 | 现落点 | 层号 |
| --- | --- | --- |
| `math3d` | `include/termchart/math/spatial3d/` | L1（随 `math`） |
| `math4d` | `include/termchart/math/spatial4d/` | L1（随 `math`） |
| `chart3d` | `include/termchart/chart/spatial3d/` | L12（随 `chart`） |
| `chart4d` | `include/termchart/chart/spatial4d/` | L12（随 `chart`） |

层号规则不变：模块 = `include/termchart/` 下的一级目录，子目录不单独编号，因此
`spatial3d` 不能 include `chart`，`chart/spatial4d` 也不能碰 `render`（`chart>render` 禁止边原样生效）。

## 2. 向量去重：只留一份 `math/vec`

合并前 `math3d::Vec3` / `math4d::Vec4` 是各自私有的 3 分量 / 4 分量结构（成员 `.x/.y/.z/.w`）。
现在统一复用 `math/vec/`：

| 类型 | 落点 | 说明 |
| --- | --- | --- |
| `math::vec::Vec2` / `Vec3` / `Vec4` | `math/vec/vec{2,3,4}.hpp` | 全部是 `math::vec::Unit<Dim, double>` 的别名；`Vec3{a,b,c}` 走变参构造 |
| `Unit<Dim,Scalar>` | `math/vec/unit.hpp` | CRTP 算子基类；`operator[]` 取分量，2/3 分量另有 `.x/.y/.z` 具名成员 |
| 自由函数算子 | `math/vec/vec_utils.hpp` | `cross(a,b)` / `dot` / `length` / `normalized` 是**自由函数**，不是成员（迁移时最常踩） |
| 分量重排 | `math/vec/vec_swizzle.hpp` | `.xyz` 之类的 swizzle 视图 |

因此 `Vec4` 的分量访问必须写 `p[3]`，`p.w` 不存在；`Vec3` 仍可 `p.x`。

## 3. math 侧落点表

| 规划项 | 真实文件 | 状态与说明 |
| --- | --- | --- |
| 4×4 齐次矩阵 | `math/spatial3d/mat4.hpp` | 行主序 `double m[16]`；`translate`/`scale`/`rotate_axis`/`ortho`/`look_at`/`perspective_mutable` 为静态成员；`transform(Vec3)` / `clip_w` 为成员；另有同名自由函数做兼容层 |
| 3D 相机 | `math/spatial3d/camera.hpp` | `Camera{eye,target,up,fovy_deg,aspect,near,far}` + `orbit()`（球坐标取景）、`basis()`、`project()`、**`project_batch()`** |
| 相机矩阵缓存 | `math/spatial3d/camera.hpp` | `mutable bool dirty_` + `ensure()` 惰性重建 `view_`/`proj_`/`vp_`；`invalidate()` 显式失效。`Camera` 是值语义的小结构，改任何字段后 `project()` 会自动重算，只有批量路径才需要复用 |
| `Projected` | `math/spatial3d/camera.hpp` | `{x, y, depth, visible}`；深度**只用于着色**（0=近，1=远），不做 z-buffer |
| 5×5 齐次矩阵 | `math/spatial4d/mat5.hpp` | `transform(Vec4)` / `clip_h`；`translate`/`scale`/`rotate_plane(i,j)` + 六个具名 `rotate_xy/xz/xw/yz/yw/zw` |
| 4D 相机 | `math/spatial4d/camera4.hpp` | `Camera4{distance,focal,near}`；`project(Vec4)` 里 `w_view = distance - w`、`scale = focal / w_view`（即齐次除 W）；`focal_from_fov_deg(deg)` |
| 4D 叉积与法向 | `math/spatial4d/cross4.hpp` | `cross4(a,b,c)`（4D 三重叉积，模长 = 平行六面体 3-体积）、`canonical_normal4`（法向"首个非零分量为正"的取反约定）、`normal4_from_edges`（退化判据 `|n| > 1e-12`）。超平面与切片共用这一份，不再各自内联 |
| 4D 正多胞体线框 | `math/spatial4d/polytope4.hpp` | `tesseract4`（16 顶点/32 边）、`simplex4`（5/10）、`cell16_4`（8/24）、`cell24_4`（24/96），统一 `Polytope4{vertices, edges}` + `degrees()`；边长由 `edge_length` 参数定，`Edge4` 与 `chart::spatial4d::Edge` 同型，可直接喂 `wire4d` |
| 4D 超平面切片 | `math/spatial4d/slice4.hpp` | `slice_wire4` / `slice_axis4` / `slice_polytope4`：按超平面求线框交点集（贴平面端点 + 异侧边交点，已去重）。给的是点集，不是成环的截面多边形 |

`math/` 其余子目录（`geom`/`matrix`/`mesh`/`signal`/`stats`/`scalar`/`interpolate`/`random`）与 3D/4D 无重叠，
`mesh` 是网格拓扑（顶点/面索引），不是 3D 渲染。

## 4. chart 侧：投影缝与两阶段 4D

### 4.1 `IProjector` 是唯一的投影缝

```
chart::spatial3d::IProjector          纯虚：Vec3 --(含 viewport)--> Projected
        ├── Projector3D               Mat4 + Camera 的薄封装（默认路径）
        └── chart::spatial4d::Projector4D
                Vec4 --(Mat5 旋转 + 透视除 W)--> Vec3 --(内层 IProjector)--> 画布
```

| 落点 | 说明 |
| --- | --- |
| `chart/spatial3d/projector.hpp` + `src/chart/spatial3d/projector.cpp` | `IProjector` 纯虚接口 + `Projector3D`。虚析构是 key function，落 `src/` 保证 vtable 单一锚点 |
| `chart/spatial4d/projector.hpp` + `src/chart/spatial4d/projector.cpp` | `Projector4D : spatial3d::IProjector`；持有 `Mat5 rotation_`、`Camera4 camera_`、`std::shared_ptr<IProjector> inner_`（默认 `Projector3D`） |
| `chart/spatial3d/scatter.hpp` / `surface.hpp` | 尾参 `const IProjector* projector = nullptr`；nullptr 时按 opts 现算 `Projector3D`（**既有行为逐字节不变**），非空则全权委托、忽略 opts 里的视角参数 |
| `chart/spatial4d/wire.hpp` | `wire4d(verts, edges, opts, const Projector4D&)`；越界索引跳过，任一端不可见的边整段丢弃 |
| `chart/spatial3d/common.hpp` | `shade(t)`（深度→颜色）与 `make_camera(cols, rows, az, el, fovy, center, radius)`（按包围盒自动取景） |

`Projector4D` 覆写了 `Vec3` 入口并转发给 `inner_`，因此它也能直接插进 `scatter3d` / `surface3d`——
4D 点云可以先被 4D 相机压到 3D 再走同一套 3D 绘图器。

### 4.2 两阶段的语义

- 第一阶段（4D→3D）：`Mat5` 做 6 个旋转平面中任意平面同时在转，然后**除以 W**；`w_view <= near`
  的点判为不可见（相机后方/近裁剪内），不产生投影。
- 第二阶段（3D→2D）：由 `inner_` 完成，通常是 `Projector3D`；换一个 `inner_`（例如正交投影或
  别人的 `IProjector`）不需要动 `wire4d`。
- 出口不变：`wire4d` / `scatter3d` / `surface3d` 一律产 `scene::Scene`，之后走既有
  `Scene → Canvas`（braille 2×4 描边 / halfblock 1×2 填充）、SVG、PNG 或 GUI `SceneRenderer`，
  3D/4D 不新增任何光栅化代码。

## 5. 边界与已知限制

- **没有 z-buffer，也不打算做**：`Projected::depth` 只喂 `shade()` 着色；实体填充与遮挡排序
  （面级深度排序 / 画家算法）仍是 backlog 项。
- **4D 只到线框/点云**：`wire4d` 发射线段与顶点方块，没有 4D 曲面实体。切片只给交点集
  （`math/spatial4d/slice4.hpp`），不做截面成环/面重建，也没有 4D 实体裁剪与布尔运算。
- **4D 交互轨迹球未做**：示例只做固定平面自转（XW+YZ），没有任意 4D 旋转控制器。
- **不做隐式曲面/等值面**：`surface3d` 吃的是 `std::function<double(double,double)>` 高度场。
- **坐标系约定**：行主序矩阵、右手系、`up` 与视线近平行时自动换备用上方向（`basis()` 里判
  `|dot| > 0.999`）；`make_camera` 的距离按包围球半径缩放，因此不同量级的数据不需要手调。

## 6. 验证与回归

- 单测：`tests/unit/math/spatial3d/test_spatial3d.cpp`、`tests/unit/math/spatial4d/test_spatial4d.cpp`、
  `tests/unit/chart/spatial3d/test_scatter_surface.cpp`、`tests/unit/chart/spatial4d/test_wire4d.cpp`。
- 示例：`examples/72_3d.cpp`（散点/曲面）、`74_hypercube_4d.cpp`（4D 线框终端版）、
  `75_gui_cjk_4d.cpp`（Scene→SceneRenderer→PNG）、`showcase/panorama_tui.cpp` / `panorama_gui.cpp`
  （3D + 4D 同屏）、`plugins/gui_win32/example/hypercube_4d_demo.cpp`（真窗口）。
- 护栏：`python tools/check_layers.py`（子模块层号）、`python tools/check_header_only.py`
  （`header_only.txt` 里的纯头子模块）；新增有虚函数的头必须配 `src/` 同名 `.cpp`。
