// trig_ext —— math/trig_ext.hpp —— 角度/弧度与周期波形（header-only）
// math/trig_ext.hpp —— 角度/弧度与周期波形（header-only）
#ifndef TERMCHART_MATH_TRIG_EXT_HPP
#define TERMCHART_MATH_TRIG_EXT_HPP

#include <cmath>

namespace termchart::math::trig {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 2.0 * kPi;

[[nodiscard]] constexpr double deg_to_rad(double degrees) noexcept { return degrees * kPi / 180.0; }
[[nodiscard]] constexpr double rad_to_deg(double radians) noexcept { return radians * 180.0 / kPi; }

// 折进 [-pi, pi)；非有限值原样返回。
[[nodiscard]] inline double wrap_angle(double radians) noexcept {
    if (!std::isfinite(radians)) return radians;
    double result = std::fmod(radians + kPi, kTwoPi);
    if (result < 0.0) result += kTwoPi;
    return result - kPi;
}

// pingpong：在 [0, period] 之间往返；period <= 0 返回 0。
[[nodiscard]] inline double pingpong(double value, double period) noexcept {
    if (!(period > 0.0) || !std::isfinite(value)) return 0.0;
    const double cycle = std::fmod(value, 2.0 * period);
    const double v = cycle < 0.0 ? cycle + 2.0 * period : cycle;
    return v <= period ? v : 2.0 * period - v;
}

[[nodiscard]] inline double sawtooth(double value, double period = kTwoPi) noexcept {
    if (!(period > 0.0)) return 0.0;
    const double v = std::fmod(value, period);
    return v < 0.0 ? v + period : v;
}

// 三角波，输出 [-1,1]。
[[nodiscard]] inline double triangle_wave(double value, double period = kTwoPi) noexcept {
    return 2.0 * pingpong(value, period) / period - 1.0;
}

}  // namespace termchart::math::trig

#endif  // TERMCHART_MATH_TRIG_EXT_HPP
