// vec_utils —— math/vec/utils.hpp —— 向量插值、限长、反射/折射、投影、正交（header-only）
// math/vec/utils.hpp —— 向量插值、限长、反射/折射、投影、正交（header-only）
#ifndef TERMCHART_MATH_VEC_UTILS_HPP
#define TERMCHART_MATH_VEC_UTILS_HPP

#include <cmath>

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

template <std::size_t Dim, class Scalar>
[[nodiscard]] constexpr Unit<Dim, Scalar> lerp(const Unit<Dim, Scalar>& a,
                                               const Unit<Dim, Scalar>& b,
                                               Scalar t) noexcept {
    Unit<Dim, Scalar> out{};
    for (std::size_t i = 0; i < Dim; ++i) out[i] = a[i] + (b[i] - a[i]) * t;
    return out;
}

// 长度钳到 [0, max_length]；零向量/非有限长度返回零向量。
template <std::size_t Dim, class Scalar>
[[nodiscard]] inline Unit<Dim, Scalar> clamp_length(const Unit<Dim, Scalar>& v,
                                                    Scalar max_length) noexcept {
    const Scalar len = v.length();
    if (!(len > Scalar{})) return {};
    if (len <= max_length) return v;
    return v * (max_length / len);
}

template <std::size_t Dim, class Scalar>
[[nodiscard]] constexpr Unit<Dim, Scalar> reflect(const Unit<Dim, Scalar>& v,
                                                  const Unit<Dim, Scalar>& normal) noexcept {
    return v - normal * (Scalar{2} * v.dot(normal));
}

// eta = n1/n2；全反射返回零向量。
template <std::size_t Dim, class Scalar>
[[nodiscard]] inline Unit<Dim, Scalar> refract(const Unit<Dim, Scalar>& v,
                                               const Unit<Dim, Scalar>& normal,
                                               Scalar eta) noexcept {
    const Scalar dot = v.dot(normal);
    const Scalar k = Scalar{1} - eta * eta * (Scalar{1} - dot * dot);
    if (k <= Scalar{}) return {};
    return v * eta - normal * (eta * dot + static_cast<Scalar>(std::sqrt(k)));
}

template <std::size_t Dim, class Scalar>
[[nodiscard]] constexpr Unit<Dim, Scalar> project(const Unit<Dim, Scalar>& v,
                                                  const Unit<Dim, Scalar>& onto) noexcept {
    const Scalar denom = onto.dot(onto);
    if (denom == Scalar{}) return {};
    return onto * (v.dot(onto) / denom);
}

// 返回与 onto 正交的分量。
template <std::size_t Dim, class Scalar>
[[nodiscard]] constexpr Unit<Dim, Scalar> orthogonal(const Unit<Dim, Scalar>& v,
                                                     const Unit<Dim, Scalar>& onto) noexcept {
    return v - project(v, onto);
}

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_UTILS_HPP
