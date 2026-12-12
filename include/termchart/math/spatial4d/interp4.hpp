// interp4.hpp —— 4D 插值（4-单形重心 / 网格四线性 / 距离反比），header-only

//
// 三种插值对应三种输入形态，别混用：
//   1. 散点 + 4-单形：重心插值，值在 5 个顶点值张成的仿射函数上精确，单形外的点
//      给的是线性外推（这对可视化是有用的，所以不钳制、不报错）；
//   2. 规则网格：坐标给的是**索引空间**的浮点下标（不是物理坐标），四线性取 16 个角；
//      越界钳制到边界（体数据的常规语义）；
//   3. 散点无拓扑：Shepard 距离反比，p 与样本重合时直接返回该样本值（避免 0/0）。
//
// 失败形态：单形退化（barycentric 失败）返回 false 且不写 out；距离反比样本为空、
// 或全部距离为 0 且没有任何重合点，同样返回 false。
#ifndef TERMCHART_MATH_SPATIAL4D_INTERP4_HPP
#define TERMCHART_MATH_SPATIAL4D_INTERP4_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/simplex4.hpp"

namespace termchart::math::spatial4d {

/// 4-单形内重心插值；单形退化时返回 false。
[[nodiscard]] inline bool barycentric_interp4(const Simplex4& simplex,
                                              const std::array<double, 5>& values,
                                              const Vec4& p, double& out) {
    std::array<double, 5> lambda{};
    if (!simplex.barycentric(p, lambda)) return false;
    double acc = 0.0;
    for (std::size_t i = 0; i < 5; ++i) acc += lambda[i] * values[i];
    out = acc;
    return true;
}

/// 规则网格四线性插值。coords 是**索引空间**的浮点下标（0 ≤ coords[i] ≤ dims[i]−1），
/// dims 按行主序（轴 0 最慢）。越界钳制。数据量不足时返回 false。
[[nodiscard]] inline bool lattice4_interp(std::span<const double> values,
                                          const std::array<std::size_t, 4>& dims,
                                          const Vec4& coords, double& out) {
    for (std::size_t i = 0; i < 4; ++i) {
        if (dims[i] == 0) return false;
    }
    const std::size_t total = dims[0] * dims[1] * dims[2] * dims[3];
    if (values.size() < total) return false;

    std::array<std::size_t, 4> i0{};
    std::array<std::size_t, 4> i1{};
    std::array<double, 4> t{};
    for (std::size_t axis = 0; axis < 4; ++axis) {
        const double last = static_cast<double>(dims[axis] - 1);
        const double c = std::clamp(coords[axis], 0.0, last);
        const double base = std::floor(c);
        i0[axis] = static_cast<std::size_t>(base);
        i1[axis] = std::min(i0[axis] + 1, dims[axis] - 1);
        t[axis] = c - base;
    }

    const std::size_t s1 = dims[3];
    const std::size_t s2 = dims[2] * dims[3];
    const std::size_t s3 = dims[1] * dims[2] * dims[3];
    double acc = 0.0;
    for (int corner = 0; corner < 16; ++corner) {
        const std::array<std::size_t, 4> index{
            (corner & 1) ? i1[0] : i0[0], (corner & 2) ? i1[1] : i0[1],
            (corner & 4) ? i1[2] : i0[2], (corner & 8) ? i1[3] : i0[3]};
        double weight = 1.0;
        for (std::size_t axis = 0; axis < 4; ++axis) {
            const bool high = ((corner >> axis) & 1) != 0;
            weight *= high ? t[axis] : (1.0 - t[axis]);
        }
        acc += weight * values[index[0] * s3 + index[1] * s2 + index[2] * s1 + index[3]];
    }
    out = acc;
    return true;
}

/// Shepard 距离反比（power=2 为经典 IDW）。p 与某样本重合时直接取该样本值。
[[nodiscard]] inline bool idw_interp4(std::span<const Vec4> points,
                                      std::span<const double> values, const Vec4& p,
                                      double& out, double power = 2.0) {
    if (points.empty() || points.size() != values.size()) return false;
    constexpr double kCoincident = 1e-24;
    double weight_sum = 0.0;
    double value_sum = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const Vec4 d = p - points[i];
        const double distance2 = d.dot(d);
        if (distance2 <= kCoincident) {
            out = values[i];
            return true;
        }
        const double w = std::pow(distance2, -0.5 * power);
        weight_sum += w;
        value_sum += w * values[i];
    }
    if (!(weight_sum > 0.0)) return false;
    out = value_sum / weight_sum;
    return true;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_INTERP4_HPP
