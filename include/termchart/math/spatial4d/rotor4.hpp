// rotor4.hpp —— 4D 旋量（双四元数）表示（header-only）
//
// 4D 旋转最紧凑正确的表示不是 6 个角（有 ±2π 周期与等角退化），而是**两个单位
// 四元数**：p' = qL·p·qR*。它把 SO(4) = (S³×S³)/{±1} 的双覆盖直接摆出来：
// 复合只需两组四元数乘法，插值只需两次 S³ slerp，且没有万向锁。
//
// 分量约定 q = (实部, i, j, k)，与 so4_sampling 的左/右乘矩阵一致。
#ifndef TERMCHART_MATH_SPATIAL4D_ROTOR4_HPP
#define TERMCHART_MATH_SPATIAL4D_ROTOR4_HPP

#include <cmath>

#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/so4_sampling.hpp"

namespace termchart::math::spatial4d {

struct Rotor4 {
    Vec4 l{1.0, 0.0, 0.0, 0.0};  // 左乘四元数
    Vec4 r{1.0, 0.0, 0.0, 0.0};  // 右乘四元数
};

// 四元数乘法（分量式，不借 vec3 叉积：这里的 4 个分量是 (1,i,j,k) 不是 (x,y,z)）。
[[nodiscard]] inline Vec4 quat_mul(const Vec4& a, const Vec4& b) noexcept {
    const double a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
    const double b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
    return Vec4{a0 * b0 - a1 * b1 - a2 * b2 - a3 * b3,
                a0 * b1 + a1 * b0 + a2 * b3 - a3 * b2,
                a0 * b2 - a1 * b3 + a2 * b0 + a3 * b1,
                a0 * b3 + a1 * b2 - a2 * b1 + a3 * b0};
}

[[nodiscard]] inline Vec4 quat_conj(const Vec4& q) noexcept {
    return Vec4{q[0], -q[1], -q[2], -q[3]};
}

[[nodiscard]] inline Vec4 quat_normalize(const Vec4& q) noexcept {
    const double len = q.length();
    if (!(len > 1e-12)) return Vec4{1.0, 0.0, 0.0, 0.0};
    return q * (1.0 / len);
}

[[nodiscard]] inline Rotor4 rotor4_identity() noexcept { return Rotor4{}; }

// 复合：先作用 b 再作用 a —— (aL bL, aR bR) 的推导见文件头。
[[nodiscard]] inline Rotor4 rotor4_mul(const Rotor4& a, const Rotor4& b) noexcept {
    Rotor4 out;
    out.l = quat_mul(a.l, b.l);
    out.r = quat_mul(a.r, b.r);
    return out;
}

// 作用在 4 维向量上：p' = qL · p · qR*（p 视为纯四元数）。
[[nodiscard]] inline Vec4 rotor4_apply(const Rotor4& q, const Vec4& v) noexcept {
    return quat_mul(quat_mul(q.l, v), quat_conj(q.r));
}

// 逆：单位四元数取共轭，且左右互换顺序。
[[nodiscard]] inline Rotor4 rotor4_inverse(const Rotor4& q) noexcept {
    Rotor4 out;
    out.l = quat_conj(q.l);
    out.r = quat_conj(q.r);
    return out;
}

[[nodiscard]] inline Rotor4 rotor4_normalized(const Rotor4& q) noexcept {
    Rotor4 out;
    out.l = quat_normalize(q.l);
    out.r = quat_normalize(q.r);
    return out;
}

[[nodiscard]] inline Mat5 rotor4_to_mat5(const Rotor4& q) noexcept {
    return so4_from_quaternion_pair(q.l, q.r);
}

// 两次 S³ slerp 组成 4D 插值：这是 rotor 表示最直接的收益。
// 每对四元数都要处理双覆盖（点积为负时先取反，否则会绕远路转 2π−θ）。
[[nodiscard]] inline Vec4 quat_slerp(const Vec4& a, const Vec4& b, double t) noexcept {
    double d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    Vec4 bb = b;
    if (d < 0.0) {
        bb = b * -1.0;
        d = -d;
    }
    if (d > 0.9995) {  // 太近：线性插值 + 归一化，避免 sin 除零
        return quat_normalize(a + (bb - a) * t);
    }
    const double theta = std::acos(d);
    const double s = std::sin(theta);
    const double w1 = std::sin((1.0 - t) * theta) / s;
    const double w2 = std::sin(t * theta) / s;
    return a * w1 + bb * w2;
}

[[nodiscard]] inline Rotor4 rotor4_slerp(const Rotor4& a, const Rotor4& b, double t) noexcept {
    Rotor4 out;
    out.l = quat_slerp(a.l, b.l, t);
    out.r = quat_slerp(a.r, b.r, t);
    return out;
}

// 双旋转（两个角 + 两个平面）从 rotor 直接得到：把 qL、qR 各自分解成
// "等角部分" 与 "差角部分"，两个角就是 (αL + αR) 与 (αL − αR)。
// 这里只提供角度：平面由 so4_decompose 给出（需要矩阵口径的基）。
struct Rotor4Angles {
    double angle[2] = {0.0, 0.0};
    bool ok = false;
};

[[nodiscard]] inline Rotor4Angles rotor4_angles(const Rotor4& q) noexcept {
    Rotor4Angles out;
    const Vec4 l = quat_normalize(q.l);
    const Vec4 r = quat_normalize(q.r);
    const double a = std::acos(std::fmin(1.0, std::fabs(l[0])));  // 等角部分
    const double b = std::acos(std::fmin(1.0, std::fabs(r[0])));  // 差角部分
    out.angle[0] = std::fmin(6.283185307179586, 2.0 * (a + b));
    out.angle[1] = std::fmin(6.283185307179586, std::fabs(2.0 * (a - b)));
    out.ok = true;
    return out;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_ROTOR4_HPP
