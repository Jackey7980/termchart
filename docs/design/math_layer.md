# L03_math：纯数学引擎结构落点

本文是 `docs/design/planning/L03_math数学库层结构文档（修订版）.md` 与 `docs/design/planning/L03_math_Vec泛化方案（策略A）（修订版）(1).md`
的落地对照表：**目录与文件严格按文档 9 个子模块分组**，实现上按策略 A 收敛到单一
`Unit<Dim,Scalar>` 模板。以源码为准。

## 1. 边界

L03 只提供纯数学：标量、向量、矩阵、几何、随机、统计、插值、信号、网格。
不包含字体/基线/CJK 宽度（那属于 L06_font，`font_metric.hpp` 早已迁出），
不包含数据框/图表/渲染语义。L03=1 层，只依赖 core 基础，不碰上层。

## 2. 目录树（与文档一致）

```
include/termchart/
├── math.hpp                      # 层内聚合入口（仅外部使用，见 5.3 限制）
└── math/
    ├── scalar/
    │   ├── scalar_base.hpp       # sign/approx_eq/clamp/wrap/remap/frac/safe_div
    │   ├── easing.hpp            # 缓动曲线族（自 util 下沉，命名空间 termchart::math）
    │   ├── trig_ext.hpp          # deg/rad、wrap_angle、pingpong、锯齿波、三角波
    │   ├── approx.hpp            # fast_sqrt、fast_atan
    │   ├── special_scalar.hpp    # sigmoid/logit/softplus/sinc/阶乘/组合数
    │   ├── special.hpp           # gamma/ln_gamma/erf/erfc/Bessel（既有实现）
    │   └── power.hpp             # 常量求值幂与立方根
    ├── vec/
    │   ├── unit.hpp              # Unit<Dim,Scalar> 唯一结构定义（+ .cpp 显式实例化）
    │   ├── vec2.hpp / vec3.hpp / vec4.hpp   # 维度别名（Vec2/Vec3/Vec4 等）
    │   ├── vec_swizzle.hpp       # swizzle<I...>、xy/xyz
    │   └── vec_utils.hpp         # lerp/clamp_length/reflect/refract/project/orthogonal
    ├── matrix/
    │   ├── matrix.hpp            # 通用 Matrix<Rows,Cols,Scalar>
    │   ├── mat2.hpp / mat3.hpp / mat4.hpp
    │   ├── mat2x3.hpp            # 2D 仿射（平移/缩放/旋转/剪切）
    │   ├── mat_decompose.hpp     # 仿射分解：平移/缩放/旋转/剪切
    │   └── linalg.hpp            # 线性代数工具（+ .cpp）
    ├── geom/                     # aabb segment ray circle plane ellipse
    │                             # bezier spline polygon arc
    ├── random/
    │   ├── random.hpp            # xorshift64* + 均匀/整型/高斯/指数
    │   └── random_distro.hpp     # 圆盘/环/球面/半球/多边形采样
    ├── stats/
    │   ├── stats.hpp             # 均值/方差/中位数/分位数（既有）
    │   ├── stats_filter.hpp      # 移动平均/高斯平滑/中值滤波
    │   ├── stats_histogram.hpp   # 分箱/直方图
    │   └── stats_fit.hpp         # 线性/多项式最小二乘、R²
    ├── interpolate/
    │   ├── interpolate.hpp       # 一维插值真源（linear/Cubic/Pchip）
    │   ├── interp_1d.hpp         # 子命名空间 + 最近邻/单调插值补充
    │   └── interp_2d.hpp         # 双线性/双三次
    ├── signal/
    │   ├── signal_window.hpp     # Hanning/Hamming/Blackman/Rectangular
    │   ├── signal_deriv_integral.hpp  # 差分/累加积分
    │   └── fft.hpp               # 既有 FFT
    ├── mesh/
    │   ├── mesh_prim.hpp         # 平面/球/柱/环网格
    │   ├── mesh_utils.hpp        # 法线/切线/包围盒/退化三角形剔除
    │   ├── mesh_simplify.hpp     # 二次误差度量（QEM）边折叠简化
    │   ├── mesh_repair.hpp       # 焊接重复顶点/去重复面/去退化面/定向/补洞/压缩
    │   └── mesh_io.hpp           # OBJ（读写）/ PLY / STL 解析
    ├── spatial4d/
    │   ├── mat5.hpp              # 5×5 齐次矩阵 + 六个旋转平面（.xw/.yz 等）
    │   ├── camera4.hpp           # 4D→3D 透视（除以 W）+ 视场角换算
    │   ├── rotation4/rotor4/so4/so4_sampling.hpp   # 4D 旋转的多种表示与采样
    │   ├── polytope4.hpp         # 胞元/边表（tesseract、16-cell 等）
    │   ├── slice4.hpp            # 超平面切片（4D → 3D 截面）
    │   ├── hyperplane.hpp        # 超平面 + 带符号距离
    │   ├── bounds4.hpp           # 4D 包围盒
    │   ├── simplex4.hpp          # 4D 单形：4D 体积/重心坐标/内外判定/面法向
    │   ├── hull4.hpp             # 4D 凸包（3D 小凸包的 3D 凸包拼接）
    │   ├── delaunay4.hpp         # 4D Delaunay（增量插入 + 空球判定）
    │   ├── hopf.hpp              # Hopf 纤维化（S³ → S²，纤维旋转/相位）
    │   ├── interp4.hpp           # 重心 / 张量积格点 / IDW 插值
    │   ├── field4.hpp            # 4D 标量场（四线性采样 + 中心差分梯度）
    │   ├── field4_ops.hpp        # 逐点算子 / 一阶二阶导 / 散度 / 旋度 / 归约 / 重采样
    │   └── marching4.hpp         # 4D 等值面 → 三角网格（每 5-cell 拆 5 个四面体）
    └── color_space.hpp           # 色彩空间转换（文档未单列子目录，留根）
```

`math.hpp` 只在 `include/termchart/` 顶层，是 L03 的聚合入口。`tools/check_layers.py`
把它加入 `EXEMPT_FILES`（与 `termchart.hpp` / `termchart_full.hpp` 同处理），因为顶层
文件无目录可判模块；它本身只 include `math/` 自己的子头，不会引入越层依赖。

## 3. 策略 A 的三处刻意偏差（关键）

目录与文档一致，但**实现形态**按策略 A 与编译器约束做了三处收缩：

1. **`vec2/3/4.hpp` 是别名头，不是三个独立结构体**：结构体只有 `Unit<Dim,Scalar>`
   一份（策略 A 的核心），三个维度头只提供 `Vec2/Vec2f/Vec2i` 这类人话别名，
   零转发开销、零重复实现。`vec/unit.cpp` 对主力四组
   `Unit<2/3,float/double>` 做 `extern template` 显式实例化（含 `distance`）。
2. **不用匿名 union 实现 `v.x/v.y`**：匿名 struct 是 GNU 扩展，本工程
   `-Wpedantic` + CI `-Werror` 会直接失败。Dim=2/3 偏特化**直接放命名成员**，
   `operator[]` 用 `constexpr` 条件映射；内存布局完全相同（2/3 个 Scalar，无填充），
   且标准合规。也**不加 `alignas` 强制 16 字节对齐**：`Unit<3,float>` 强对齐会多占
   4 字节，并为跨平台二进制分发制造新的对齐假设。
3. **`operator==` 写自由函数而非成员**：C++20 的 member `operator==` 会生成反向候选，
   GCC `-Wall` 对同名类型比较报 "ambiguous, even though reversed"；自由函数无此问题。

`matrix/mat4.hpp` 同理只做纯矩阵代数（`Mat4 = Matrix<4,4,Scalar>` + 高斯消元求 det/inverse）。
**注意有两个 `mat4.hpp`**：`math/matrix/mat4.hpp` 是泛型模板矩阵（任意标量、模板算），
`math/spatial3d/mat4.hpp` 是行主序 `double m[16]` 的相机矩阵（`look_at`/`perspective_mutable`/
`transform(Vec3)`），两者不互相依赖。3D/4D 的变换与投影语义全在 `math/spatial3d`、
`math/spatial4d`（同在 L1 math 内，子模块可达），结构落点与两阶段 4D 投影见
[three_d_and_4d.md](three_d_and_4d.md)。

## 4. 黄金法则

数学库 121 个头里只有三个带 `.cpp`（`vec/unit.cpp` 显式实例化、`scalar/easing.cpp`、
`matrix/linalg.cpp`），其余全部 header-only + `inline`/`constexpr`；
`cmake/header_only.txt` 是唯一真源。`tools/check_layers.py` 保证 L03 不反向依赖
data/chart/gui，也不与 util 同层互相依赖（`easing` 迁入后已无 `math → util` 边）。

## 5. 验证

`tests/unit/math/test_math_layer.cpp` 覆盖全部结构点：
四组预实例化与 `Unit<2,int>` 冷门组合、`sizeof` 布局、命名成员与 `constexpr` 运算、
四组 `distance`、向量工具、标量/三角/近似/特殊函数、矩阵/仿射/分解、
10 类几何原语、可复现随机与几何采样、统计滤波/直方图/拟合、插值/信号/网格。
