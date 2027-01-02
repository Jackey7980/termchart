// vec_swizzle —— math/vec/swizzle.hpp —— 分量重组/洗牌（header-only）
// math/vec/swizzle.hpp —— 分量重组/洗牌（header-only）
#ifndef TERMCHART_MATH_VEC_SWIZZLE_HPP
#define TERMCHART_MATH_VEC_SWIZZLE_HPP

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

// swizzle<2,0,1>(v) → 用 v[2],v[0],v[1] 组成新向量。索引越界是调用方 bug（无运行时检查）。
template <std::size_t... Indices, std::size_t Dim, class Scalar>
[[nodiscard]] constexpr Unit<sizeof...(Indices), Scalar> swizzle(
    const Unit<Dim, Scalar>& value) noexcept {
    return {value[Indices]...};
}

[[nodiscard]] constexpr Unit<2, double> xy(const Unit<3, double>& v) noexcept {
    return {v.x, v.y};
}
[[nodiscard]] constexpr Unit<3, double> xyz(const Unit<4, double>& v) noexcept {
    return {v[0], v[1], v[2]};
}

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_SWIZZLE_HPP
