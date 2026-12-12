// cross4.hpp —— 4D 三重叉积 / 超平面法向（header-only）
//
// 4D 里"垂直于三条向量"的那个方向就是三重叉积：n = cross4(a,b,c)，模长等于
// 三向量张成的平行六面体的 3-体积。它是 4D 超平面法向的唯一来源（hyperplane）、
// 也是 4D 多胞体面法向与切片方向的原语（polytope4 / slice4）。
//
// 两个必须写在契约里的点：
//   1. 退化判据用 |n| 而不是某个坐标：三向量线性相关时 n 全零，符号毫无意义。
//   2. 超平面没有方向（n 与 −n 是同一张平面）。要比较两张平面必须先把符号统一，
//      否则同一组端点换个顺序就得到相反法向，"点在平面上侧还是下侧"会随机翻转。
#ifndef TERMCHART_MATH_SPATIAL4D_CROSS4_HPP
#define TERMCHART_MATH_SPATIAL4D_CROSS4_HPP

#include <cstddef>

#include "termchart/math/vec/vec4.hpp"

namespace termchart::math::spatial4d {

using Vec4 = vec::Vec4;

// 3×3 行列式：4D 叉积的余子式单元。参数是三个"行"，det3(a,b,c) = a·(b×c)。
[[nodiscard]] inline double det3(const double a[3], const double b[3], const double c[3]) noexcept {
    return a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) +
           a[2] * (b[0] * c[1] - b[1] * c[0]);
}

// 4D 三重叉积：结果同时正交于 a、b、c，方向由右手约定（第 i 分量取 (−1)^i 余子式）。
// 三向量共面时返回零向量，调用方必须自己判 |n|。
[[nodiscard]] inline Vec4 cross4(const Vec4& a, const Vec4& b, const Vec4& c) noexcept {
    Vec4 n{};
    for (int i = 0; i < 4; ++i) {
        double m[3][3] = {};
        int row = 0;
        for (int k = 0; k < 4; ++k) {
            if (k == i) continue;
            const std::size_t kk = static_cast<std::size_t>(k);
            m[0][row] = a[kk];
            m[1][row] = b[kk];
            m[2][row] = c[kk];
            ++row;
        }
        const double sub = det3(m[0], m[1], m[2]);
        n[static_cast<std::size_t>(i)] = ((i % 2 == 0) ? -sub : sub);
    }
    return n;
}

// 单位法向的符号规范化：首个"非零"分量为正（阈值 1e-12，与退化判据同量级）。
// 输入应当是已归一化的向量；非单位输入也照常处理（不改模长）。
[[nodiscard]] inline Vec4 canonical_normal4(const Vec4& unit) noexcept {
    for (std::size_t i = 0; i < 4; ++i) {
        if (unit[i] > 1e-12) return unit;
        if (unit[i] < -1e-12) return Vec4{-unit[0], -unit[1], -unit[2], -unit[3]};
    }
    return unit;  // 全零向量（退化），原样返回
}

// 三条边 → 单位化、符号规范化后的法向。三点共线/共面退化时返回 false。
[[nodiscard]] inline bool normal4_from_edges(const Vec4& u, const Vec4& v, const Vec4& w,
                                            Vec4& out) noexcept {
    const Vec4 n = cross4(u, v, w);
    const double len = n.length();
    if (!(len > 1e-12)) return false;
    out = canonical_normal4(n * (1.0 / len));
    return true;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_CROSS4_HPP
