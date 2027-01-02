// math/scalar/exponential.hpp —— M2/M3 内核：指数衰减与阻尼振荡（纯函数）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：
//   M2 指数衰减  e^{-k t}          —— Expo / Elastic / Inertia 共用；
//   M3 阻尼振荡  e^{-ζω t}·trig    —— Elastic / Spring 欠阻尼 / Damped 共用。
//
// 口径：只做纯数学；t 未钳位，[0,1] 输出契约由缓动层保证。ζ=0 退化为
// 等幅振荡（合法），ωd = ω·√(1-ζ²) 在 ζ>1 时无实根——过阻尼走 Spring 的
// 双指数支（见 math/scalar/bezier.hpp），本文件不提供。
#ifndef TERMCHART_MATH_SCALAR_EXPONENTIAL_HPP
#define TERMCHART_MATH_SCALAR_EXPONENTIAL_HPP

#include <cmath>

namespace termchart::math {

// M2：指数衰减 e^{-k t}。k 任意实数（负 k 即指数增长，数学上合法）。
[[nodiscard]] inline double exp_decay(double k, double t) noexcept {
    return std::exp(-k * t);
}

// M3 共用件：衰减包络 e^{-ζω t}。
[[nodiscard]] inline double damped_envelope(double omega, double zeta, double t) noexcept {
    return std::exp(-zeta * omega * t);
}

// M3：阻尼余弦 e^{-ζω t}·cos(ωd t)，ωd = ω·√(1-ζ²)。
[[nodiscard]] inline double damped_cos(double omega, double zeta, double t) noexcept {
    const double wd = omega * std::sqrt(1.0 - zeta * zeta);
    return damped_envelope(omega, zeta, t) * std::cos(wd * t);
}

// M3：阻尼正弦 e^{-ζω t}·sin(ωd t)（衰减尾巴 / Damped 参数化的载体）。
[[nodiscard]] inline double damped_sin(double omega, double zeta, double t) noexcept {
    const double wd = omega * std::sqrt(1.0 - zeta * zeta);
    return damped_envelope(omega, zeta, t) * std::sin(wd * t);
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_SCALAR_EXPONENTIAL_HPP
