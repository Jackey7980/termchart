// hopf.hpp —— Hopf 纤维化 S³ → S²，header-only

//
// 把 S³ ⊂ R⁴ 写成两个复数 (z1, z2)，z1 = x + iy、z2 = z + iw，Hopf 映射取
//   h(p) = ( 2·Re(z1·conj z2), 2·Im(z1·conj z2), |z1|² − |z2|² ) ∈ S²
// 展开成实坐标就是 (2(xz+yw), 2(yz−xw), x²+y²−z²−w²)。
//
// 纤维 = S¹：整体左乘 e^{iθ} 同时旋转 (x,y) 与 (z,w) 两个平面，h 不变——这正好是
// 4D 里"等斜旋转"的一个特例，也是 4D 可视化里最常用的那根旋钮。
//
// 逆映射（给 S² 点 + 纤维相位回 S³）：取 ρ1 = sqrt((1+c)/2)，z1 = ρ1，
// z2 = (a − ib)/(2ρ1)，再整体乘 e^{iθ/2}？不——用 (z1,z2) → (e^{iθ}z1, e^{iθ}z2)
// 就行，θ 就是纤维参数，直接对应上面那对平面旋转。
//
// 退化：base 不是单位向量时先归一化；base = (0,0,-1) 时 ρ1 = 0 会除零，
// 此时取极点 (0,0,0,1)（纤维退化成一个点，相位无意义，返回定值）。
#ifndef TERMCHART_MATH_SPATIAL4D_HOPF_HPP
#define TERMCHART_MATH_SPATIAL4D_HOPF_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::math::spatial4d {

using Vec3s = vec::Unit<3, double>;

/// S³ → S²。输入会被归一化（不是单位向量也能用）。
[[nodiscard]] inline Vec3s hopf_map(const Vec4& p) noexcept {
    const double len = p.length();
    if (!(len > 1e-12)) return Vec3s{0.0, 0.0, 1.0};
    const double x = p[0] / len, y = p[1] / len, z = p[2] / len, w = p[3] / len;
    return Vec3s{2.0 * (x * z + y * w), 2.0 * (y * z - x * w),
                 x * x + y * y - z * z - w * w};
}

/// 沿纤维旋转（两个平面同角），h 保持不变。
[[nodiscard]] inline Vec4 hopf_rotate(const Vec4& p, double phase) noexcept {
    const double c = std::cos(phase);
    const double s = std::sin(phase);
    return Vec4{p[0] * c - p[1] * s, p[0] * s + p[1] * c, p[2] * c - p[3] * s,
                p[2] * s + p[3] * c};
}

/// 给定 S² 上的基点与纤维相位，取 S³ 上对应点。
[[nodiscard]] inline Vec4 hopf_fiber(Vec3s base, double phase) noexcept {
    const double len = base.length();
    if (!(len > 1e-12)) base = Vec3s{0.0, 0.0, 1.0};
    else base = base / len;

    const double a = base[0], b = base[1], c = base[2];
    const double rho1 = std::sqrt(std::max(0.0, 0.5 * (1.0 + c)));
    if (!(rho1 > 1e-12)) return Vec4{0.0, 0.0, 0.0, 1.0};  // c = -1：纤维退化
    // z1 = rho1（实数），z2 = (a − ib)/(2·rho1)
    const Vec4 point{rho1, 0.0, a / (2.0 * rho1), -b / (2.0 * rho1)};
    return hopf_rotate(point, phase);
}

/// 纤维角：S³ 上一点在其纤维上的相位（0 表示落在 hopf_fiber 的基准截面上）。
[[nodiscard]] inline double hopf_phase(const Vec4& p) noexcept {
    // 基准截面取 y = 0（z1 为实数）；相位 = atan2(y, x)
    return std::atan2(p[1], p[0]);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_HOPF_HPP
