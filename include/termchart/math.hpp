// termchart/math.hpp —— L03 数学库总聚合头
//
// 使用限制（结构文档 5.3）：仅供**外部用户**一行拉齐数学能力，库内部代码禁止
// include 本头——内部一律精确 include 具体子头，否则任何一次编译都要展开整层，
// 编译期成本会退化成"核弹"。同理，spatial3d/spatial4d 在 math 内，聚合只到 math/ 一级；data(4) 不在此聚合，
// 它们层号高于 math(1)，聚合进来会让本头反向依赖上层。
#ifndef TERMCHART_MATH_HPP
#define TERMCHART_MATH_HPP

// scalar/ —— 标量底层
#include "termchart/math/scalar/approx.hpp"
#include "termchart/math/scalar/easing.hpp"
#include "termchart/math/scalar/power.hpp"
#include "termchart/math/scalar/scalar_base.hpp"
#include "termchart/math/scalar/special.hpp"
#include "termchart/math/scalar/special_scalar.hpp"
#include "termchart/math/scalar/trig_ext.hpp"

// vec/ —— 向量
#include "termchart/math/vec/unit.hpp"
#include "termchart/math/vec/vec2.hpp"
#include "termchart/math/vec/vec3.hpp"
#include "termchart/math/vec/vec4.hpp"
#include "termchart/math/vec/vec_swizzle.hpp"
#include "termchart/math/vec/vec_utils.hpp"

// matrix/ —— 矩阵与 2D 变换
#include "termchart/math/matrix/linalg.hpp"
#include "termchart/math/matrix/mat2.hpp"
#include "termchart/math/matrix/mat2x3.hpp"
#include "termchart/math/matrix/mat3.hpp"
#include "termchart/math/matrix/mat4.hpp"
#include "termchart/math/matrix/mat_decompose.hpp"
#include "termchart/math/matrix/matrix.hpp"

// geom/ —— 几何原语
#include "termchart/math/geom/aabb.hpp"
#include "termchart/math/geom/arc.hpp"
#include "termchart/math/geom/bezier.hpp"
#include "termchart/math/geom/circle.hpp"
#include "termchart/math/geom/ellipse.hpp"
#include "termchart/math/geom/plane.hpp"
#include "termchart/math/geom/polygon.hpp"
#include "termchart/math/geom/ray.hpp"
#include "termchart/math/geom/segment.hpp"
#include "termchart/math/geom/spline.hpp"

// random/ —— 可复现随机
#include "termchart/math/random/random.hpp"
#include "termchart/math/random/random_distro.hpp"

// stats/ —— 统计与拟合
#include "termchart/math/stats/stats.hpp"
#include "termchart/math/stats/stats_fit.hpp"
#include "termchart/math/stats/stats_filter.hpp"
#include "termchart/math/stats/stats_histogram.hpp"

// interpolate/ —— 插值
#include "termchart/math/interpolate/interp_1d.hpp"
#include "termchart/math/interpolate/interp_2d.hpp"
#include "termchart/math/interpolate/interpolate.hpp"

// signal/ —— 信号处理
#include "termchart/math/signal/fft.hpp"
#include "termchart/math/signal/signal_deriv_integral.hpp"
#include "termchart/math/signal/signal_window.hpp"

// mesh/ —— 网格生成 / 简化 / 修复 / 序列化
#include "termchart/math/mesh/mesh_io.hpp"
#include "termchart/math/mesh/mesh_prim.hpp"
#include "termchart/math/mesh/mesh_repair.hpp"
#include "termchart/math/mesh/mesh_simplify.hpp"
#include "termchart/math/mesh/mesh_utils.hpp"

// 色彩空间（文档未单列子目录，属 math 的纯函数，留在根）
#include "termchart/math/color_space.hpp"

#endif  // TERMCHART_MATH_HPP
