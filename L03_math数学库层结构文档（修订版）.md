# L03_math 数学库层结构文档（修订版）

> 修订要点：`font_metric.hpp` 迁出 L03；新增类型泛化、聚合头、命名空间三项强制约束；补入落地黄金法则。详见第 8 节修订记录。

---

## 1. 层定位

L03 是**纯粹的数学引擎**，作为所有算法的基础层存在，向上为排版、图表、3D 渲染等提供标量、向量、矩阵、几何、随机、统计、插值、信号、网格能力。

边界约束：L03 只提供纯数学。它不理解任何业务概念，不持有“基线”“CJK 宽度”“字形”这类领域语义；这些由对应的业务层拿着 L03 的数学工具自行计算。

该层内部按能力域划分为 9 个子模块，统一由聚合头 `math.hpp` 对外暴露（聚合头的使用限制见 5.3）。

---

## 2. 目录树

```text
L03_math/
├── math.hpp                     # 总聚合头，统一对外入口（使用限制见 5.3）
│
├── scalar/                      # 标量底层（所有算法的基础）
│   ├── scalar_base.hpp          # 基础：sign, approx_eq, clamp, wrap, remap, frac, safe_div
│   ├── easing.hpp               # 全套缓动：in/out/in-out，弹性、弹跳、回退 (粒子Demo全靠它)
│   ├── trig_ext.hpp             # 角度弧度、wrap_angle、pingpong、锯齿波、三角波
│   ├── approx.hpp               # 近似函数：快速 sqrt、快速 atan (极速渲染时替代标准库)
│   └── special_scalar.hpp       # 伽马、sigmoid、logit、softplus、sinc、阶乘、组合数
│
├── vec/                         # 向量运算（2D/3D/4D）
│   ├── vec2.hpp / vec3.hpp / vec4.hpp
│   ├── vec_swizzle.hpp          # 向量分量重组、洗牌
│   └── vec_utils.hpp            # 向量插值、限制长度、反射、折射、投影、正交
│
├── matrix/                      # 矩阵与变换（3D图表和动画的核心）
│   ├── mat2.hpp / mat3.hpp / mat4.hpp
│   ├── mat2x3.hpp               # 2D 仿射（平移、缩放、旋转、剪切）
│   └── mat_decompose.hpp        # 矩阵分解：提取位移、旋转、缩放、剪切
│
├── geom/                        # 几何原语（画图表、碰撞检测、曲线绘制的基石）
│   ├── aabb.hpp                 # 轴对齐包围盒 (渲染剔除用)
│   ├── segment.hpp / ray.hpp    # 线段与射线：距离、相交、最近点、重叠判断
│   ├── circle.hpp / plane.hpp / ellipse.hpp
│   ├── bezier.hpp               # 二次、三次贝塞尔：求值、导数、包围盒、求根、长度
│   ├── spline.hpp               # Catmull-Rom、B样条、Hermite 插值样条 (平滑折线图)
│   ├── polygon.hpp              # 面积、重心、点包含、多边形合并
│   └── arc.hpp                  # 圆弧、扇形、弓形、椭圆弧采样
│
├── random/                      # 可复现随机数（粒子系统基石）
│   ├── random.hpp               # 均匀、整数、高斯、泊松、指数分布
│   └── random_distro.hpp        # 圆盘、球面、半球、环面、多边形内随机采样
│
├── stats/                       # 统计与数据科学（专为 Data Chart 准备）
│   ├── stats.hpp                # min/max、均值、方差、中位数、四分位数
│   ├── stats_filter.hpp         # 移动平均、高斯平滑、中值滤波 (K线图/折线图平滑)
│   ├── stats_histogram.hpp      # 分箱、直方图统计、密度估算
│   └── stats_fit.hpp            # 线性拟合、多项式拟合、最小二乘、R² 计算 (趋势线回归)
│
├── interpolate/                 # 插值（图表补点、形变动画）
│   ├── interp_1d.hpp            # 一维插值：最近邻、线性、样条、单调插值
│   └── interp_2d.hpp            # 双线性、双三次插值（给 3D 曲面补面用）
│
├── signal/                      # 信号处理（波形图和音频可视化必备）
│   ├── signal_window.hpp        # 窗函数：汉宁、汉明、布莱克曼、矩形窗
│   └── signal_deriv_integral.hpp # 离散差分、累加积分
│
└── mesh/                        # 3D 网格生成（3D Surface 图表用）
    ├── mesh_prim.hpp            # 基础网格生成：网格平面、圆环、球面、圆柱
    └── mesh_utils.hpp           # 法线计算、切线、包围盒、边折叠辅助
```

### 2.1 迁出条目

原 `L03_math/special/font_metric.hpp` 已迁出，理由与落位见 5.1。

```text
L06_font/
└── font_metric.hpp              # 字形度量、UPEM 缩放、基线、上升下降、CJK 宽度校正
                                 # （由 L06 调用 L03 的纯数学工具自行计算，L03 不再感知本文件）
```

---

## 3. 模块明细

### 3.1 入口

| 文件 | 职责 |
| --- | --- |
| `math.hpp` | 总聚合头，统一对外入口。内部代码禁止包含；见 5.3 |

### 3.2 scalar/ — 标量底层

所有算法的基础。

| 文件 | 职责 |
| --- | --- |
| `scalar_base.hpp` | 基础：`sign`、`approx_eq`、`clamp`、`wrap`、`remap`、`frac`、`safe_div` |
| `easing.hpp` | 全套缓动：in / out / in-out，弹性、弹跳、回退（粒子 Demo 全靠它） |
| `trig_ext.hpp` | 角度弧度、`wrap_angle`、`pingpong`、锯齿波、三角波 |
| `approx.hpp` | 近似函数：快速 `sqrt`、快速 `atan`（极速渲染时替代标准库） |
| `special_scalar.hpp` | 伽马、`sigmoid`、`logit`、`softplus`、`sinc`、阶乘、组合数 |

### 3.3 vec/ — 向量运算

覆盖 2D / 3D / 4D。

| 文件 | 职责 |
| --- | --- |
| `vec2.hpp` / `vec3.hpp` / `vec4.hpp` | 2D / 3D / 4D 向量 |
| `vec_swizzle.hpp` | 向量分量重组、洗牌 |
| `vec_utils.hpp` | 向量插值、限制长度、反射、折射、投影、正交 |

标量类型约束见 5.2。

### 3.4 matrix/ — 矩阵与变换

3D 图表和动画的核心。

| 文件 | 职责 |
| --- | --- |
| `mat2.hpp` / `mat3.hpp` / `mat4.hpp` | 2×2 / 3×3 / 4×4 矩阵 |
| `mat2x3.hpp` | 2D 仿射（平移、缩放、旋转、剪切） |
| `mat_decompose.hpp` | 矩阵分解：提取位移、旋转、缩放、剪切 |

标量类型约束见 5.2。

### 3.5 geom/ — 几何原语

画图表、碰撞检测、曲线绘制的基石。

| 文件 | 职责 |
| --- | --- |
| `aabb.hpp` | 轴对齐包围盒（渲染剔除用） |
| `segment.hpp` / `ray.hpp` | 线段与射线：距离、相交、最近点、重叠判断 |
| `circle.hpp` / `plane.hpp` / `ellipse.hpp` | 圆、平面、椭圆 |
| `bezier.hpp` | 二次、三次贝塞尔：求值、导数、包围盒、求根、长度 |
| `spline.hpp` | Catmull-Rom、B 样条、Hermite 插值样条（平滑折线图） |
| `polygon.hpp` | 面积、重心、点包含、多边形合并 |
| `arc.hpp` | 圆弧、扇形、弓形、椭圆弧采样 |

标量类型约束见 5.2。

### 3.6 random/ — 可复现随机数

粒子系统基石。

| 文件 | 职责 |
| --- | --- |
| `random.hpp` | 均匀、整数、高斯、泊松、指数分布 |
| `random_distro.hpp` | 圆盘、球面、半球、环面、多边形内随机采样 |

### 3.7 stats/ — 统计与数据科学

专为 Data Chart 准备。

| 文件 | 职责 |
| --- | --- |
| `stats.hpp` | min / max、均值、方差、中位数、四分位数 |
| `stats_filter.hpp` | 移动平均、高斯平滑、中值滤波（K 线图 / 折线图平滑） |
| `stats_histogram.hpp` | 分箱、直方图统计、密度估算 |
| `stats_fit.hpp` | 线性拟合、多项式拟合、最小二乘、R² 计算（趋势线回归） |

命名空间约束见 5.4；原 `mean()` 重名问题由此消解。

### 3.8 interpolate/ — 插值

图表补点、形变动画。

| 文件 | 职责 |
| --- | --- |
| `interp_1d.hpp` | 一维插值：最近邻、线性、样条、单调插值 |
| `interp_2d.hpp` | 双线性、双三次插值（给 3D 曲面补面用） |

命名空间约束见 5.4；原 `lerp()` 重名问题由此消解。

### 3.9 signal/ — 信号处理

波形图和音频可视化必备。

| 文件 | 职责 |
| --- | --- |
| `signal_window.hpp` | 窗函数：汉宁、汉明、布莱克曼、矩形窗 |
| `signal_deriv_integral.hpp` | 离散差分、累加积分 |

命名空间约束见 5.4；滑动平均一类的 `mean()` 与 `stats.hpp` 的 `mean()` 由此区分。

### 3.10 mesh/ — 3D 网格生成

3D Surface 图表用。

| 文件 | 职责 |
| --- | --- |
| `mesh_prim.hpp` | 基础网格生成：网格平面、圆环、球面、圆柱 |
| `mesh_utils.hpp` | 法线计算、切线、包围盒、边折叠辅助 |

---

## 4. 能力索引

| 能力域 | 对应文件 |
| --- | --- |
| 数值安全与比较 | `scalar_base.hpp`（`sign`、`approx_eq`、`clamp`、`wrap`、`remap`、`frac`、`safe_div`） |
| 动画缓动 | `easing.hpp` |
| 周期 / 波形 | `trig_ext.hpp`、`signal_window.hpp`、`signal_deriv_integral.hpp` |
| 性能近似 | `approx.hpp` |
| 特殊标量函数 | `special_scalar.hpp` |
| 线性代数 | `vec2/3/4.hpp`、`vec_swizzle.hpp`、`vec_utils.hpp`、`mat2/3/4.hpp`、`mat2x3.hpp`、`mat_decompose.hpp` |
| 几何求交与度量 | `aabb.hpp`、`segment.hpp`、`ray.hpp`、`circle.hpp`、`plane.hpp`、`ellipse.hpp` |
| 曲线 | `bezier.hpp`、`spline.hpp`、`arc.hpp`、`polygon.hpp` |
| 随机采样 | `random.hpp`、`random_distro.hpp` |
| 数据统计 | `stats.hpp`、`stats_filter.hpp`、`stats_histogram.hpp`、`stats_fit.hpp` |
| 插值补点 | `interp_1d.hpp`、`interp_2d.hpp` |
| 3D 网格 | `mesh_prim.hpp`、`mesh_utils.hpp` |

---

## 5. 架构评审与强制修正

以单向依赖铁律为准，以下 4 项必须在动土前焊死。

### 5.1 隐患一：font_metric.hpp 的业务污染

原设计把 `font_metric.hpp`（字形度量、UPEM、基线、CJK 宽度）放在 `L03_math/special/`，并标注“L08 依赖它”。这违反了单向依赖铁律。

- L03 是纯粹的数学引擎，不能懂“基线”和“CJK 宽度”，这些是字体（L06）的业务逻辑。
- 修正：立刻把这个文件移出 L03，扔进 `L06_font/`。L03 只提供纯数学（比如把整数映射到 [0,1] 的线性插值），字体的度量由 L06 拿着 L03 的数学工具自己算。

### 5.2 隐患二：数学库的类型缺失

`vec`、`matrix`、`geom` 如果全部写死 `float`，未来需要 `double`（高精度统计）或 `int`（网格索引计算）时，就得全部重写。

- 修正：**待定（等待补充方案）**。此项暂不落地，待补充材料到达后按原文补入，不做推测性设计。

### 5.3 隐患三：聚合头 math.hpp 的编译期核弹

`math.hpp` 作为总聚合头，如果它把所有 30 多个头文件全部 `#include` 进来，那么 L18_chart 只要 `#include <termchart/L03_math/math.hpp>`，编译时间就会瞬间爆炸，甚至引起宏冲突。

修正：

1. 内部代码严禁使用 `math.hpp`，必须精确包含，例如 `#include "../L03_math/scalar/easing.hpp"`。
2. 对外暴露的 `math.hpp` 只准用前向声明（Forward Declaration），或者做成可选的（只在最终用户用单头文件时打包）。

### 5.4 隐患四：命名空间冲突

`stats.hpp` 里有个 `mean()`，`signal_deriv_integral.hpp` 里可能也有个 `mean()`（滑动平均），`interp_1d.hpp` 里可能还有个 `lerp()`。

修正：在 L03 内部必须严格按子模块划分子命名空间，例如：

```cpp
namespace termchart::math::stats { /* ... */ }
namespace termchart::math::geom  { /* ... */ }
```

千万别全堆在 `termchart::math` 下面，否则几百个函数绝对会重名。

按此规则，9 个子模块的命名空间分布：

| 子模块 | 命名空间 |
| --- | --- |
| `scalar/` | `termchart::math::scalar` |
| `vec/` | `termchart::math::vec` |
| `matrix/` | `termchart::math::matrix` |
| `geom/` | `termchart::math::geom` |
| `random/` | `termchart::math::random` |
| `stats/` | `termchart::math::stats` |
| `interpolate/` | `termchart::math::interpolate` |
| `signal/` | `termchart::math::signal` |
| `mesh/` | `termchart::math::mesh` |

---

## 6. 落地黄金法则

1. **纯头文件 + inline**：数学库（除了少数需要查表或缓存的 `.cpp` 文件），90% 的函数必须直接写在 `.hpp` 里，并用 `inline` 修饰。这样上层调用时，编译器能直接内联展开，性能拉满。

---

## 7. 跨层依赖（修订后）

| 方向 | 说明 |
| --- | --- |
| L03 → 上层 | 无。L03 不包含、不感知任何上层业务概念（详见 5.1） |
| L06_font → L03 | L06 的 `font_metric.hpp` 调用 L03 的纯数学工具（如整数到 [0,1] 的线性插值）自行计算字形度量、UPEM 缩放、基线、上升下降、CJK 宽度校正 |
| L18_chart → L03 | 禁止通过 `math.hpp` 整体引入；必须精确包含所需子头文件（详见 5.3） |

原设计中“`special/font_metric.hpp` 被 L08 依赖”的链路已取消：L08 不再经由 L03 取得字体度量，字体度量的解析与计算责任锁死在 L06。

---

## 8. 修订记录

| 项 | 原设计 | 修订后 | 依据 |
| --- | --- | --- | --- |
| `font_metric.hpp` 归属 | `L03_math/special/font_metric.hpp`，标注“L08 依赖它” | 迁入 `L06_font/font_metric.hpp`，改为 L06 调用 L03 数学工具自行计算 | 5.1 |
| `special/` 子模块 | L03 下第 10 个子模块 | 随 `font_metric.hpp` 迁出一并移除，L03 剩 9 个子模块 | 5.1 |
| 标量类型 | 未明确（疑为写死 `float`） | 待补充方案，暂不落地 | 5.2 |
| `math.hpp` 使用约束 | 仅描述为“总聚合头，统一对外入口” | 内部禁用、外部仅前向声明或可选打包 | 5.3 |
| 命名空间 | 未划分 | 按 9 个子模块分设子命名空间 | 5.4 |
| 实现形态 | 未明确 | 纯头文件 + `inline`，仅查表/缓存类保留 `.cpp` | 6.1 |
> （注：部分内容由豆包 AI 生成）