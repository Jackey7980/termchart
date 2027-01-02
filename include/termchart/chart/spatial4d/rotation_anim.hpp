// rotation_anim —— rotation_anim.hpp —— 6 平面旋转驱动；默认 double_rotation（XY 与 ZW 同转）
// rotation_anim.hpp —— 6 平面旋转驱动；默认 double_rotation（XY 与 ZW 同转）
#ifndef TERMCHART_CHART_SPATIAL4D_ROTATION_ANIM_HPP
#define TERMCHART_CHART_SPATIAL4D_ROTATION_ANIM_HPP

#include <array>
#include <cmath>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::chart::spatial4d {

using math::spatial4d::Mat5;

enum class Plane4 { XY, XZ, XW, YZ, YW, ZW };

[[nodiscard]] inline Mat5 rotate_plane(Plane4 plane, double radians) noexcept {
    Mat5 r;
    const double c = std::cos(radians), s = std::sin(radians);
    const int a = plane == Plane4::XY || plane == Plane4::XZ || plane == Plane4::XW ? 0
                  : plane == Plane4::YZ || plane == Plane4::YW ? 1 : 2;
    const int b = plane == Plane4::XY ? 1 : plane == Plane4::XZ || plane == Plane4::YZ ? 2 : 3;
    r.at(a, a) = c; r.at(a, b) = -s;
    r.at(b, a) = s; r.at(b, b) = c;
    return r;
}

[[nodiscard]] inline Mat5 double_rotation(double theta) noexcept {
    return rotate_plane(Plane4::XY, theta) * rotate_plane(Plane4::ZW, theta);
}

[[nodiscard]] inline Mat5 rotation_at(double theta, bool twin = true) noexcept {
    return twin ? double_rotation(theta) : rotate_plane(Plane4::ZW, theta);
}

// 角度归一到 [-π,π)，防长时间旋转精度流失。
[[nodiscard]] constexpr double wrap_angle(double a) noexcept {
    constexpr double kTwoPi = 6.28318530717958647692;
    double r = std::fmod(a, kTwoPi);
    if (r >= 3.14159265358979323846) r -= kTwoPi;
    if (r < -3.14159265358979323846) r += kTwoPi;
    return r;
}

}  // namespace termchart::chart::spatial4d

#endif
