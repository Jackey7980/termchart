// math/scalar/fixed_point.hpp —— 16.16 定点：子像素坐标与深度键（header-only）
//
// 为什么需要定点：golden 快照要逐字节比，而浮点本身不保证跨平台（结构文档 8.6）。
// 判据是"凡是会进 golden 的量，必须是整数或定点"。于是：
//   * 子像素坐标统一 Q16.16（int32，1.0 == 65536），跨平台逐位一致；
//   * 深度键归一化到 [0, 65535] 的整数（uint16），深度测试只比整数。
//
// 口径：
//   * 全部 constexpr，不调用 std::lround / std::floor（C++20 里它们非 constexpr），
//     用"加 0.5 再截断"实现四舍五入（远离零方向）；
//   * 饱和而非回绕：超出 Q16.16 表示范围的值夹到 int32 端点，不产生 UB；
//   * NaN 输入按 0 处理（NaN 参与比较全为 false，被 clamp 逻辑自然吞掉）。
#ifndef TERMCHART_MATH_SCALAR_FIXED_POINT_HPP
#define TERMCHART_MATH_SCALAR_FIXED_POINT_HPP

#include <cstdint>

namespace termchart::math::scalar {

using Fixed16 = std::int32_t;

inline constexpr int kFixedFracBits = 16;
inline constexpr Fixed16 kFixedOne = static_cast<Fixed16>(1) << kFixedFracBits;  // 65536
inline constexpr double kFixedScale = 65536.0;

// Q16.16 可精确表示的实数范围（含端点）。
inline constexpr double kFixedMin = -32768.0;
inline constexpr double kFixedMax = 32767.9999847412109375;  // INT32_MAX / 65536

// 实数 -> Q16.16（饱和、四舍五入、远离零）。
[[nodiscard]] constexpr Fixed16 fixed_from_double(double v) noexcept {
    if (!(v == v)) return 0;                       // NaN
    if (v <= kFixedMin) return INT32_MIN;
    if (v >= kFixedMax) return INT32_MAX;
    const double scaled = v * kFixedScale;
    return static_cast<Fixed16>(scaled >= 0.0 ? scaled + 0.5 : scaled - 0.5);
}

[[nodiscard]] constexpr double fixed_to_double(Fixed16 v) noexcept {
    return static_cast<double>(v) / kFixedScale;
}

// (a*b) >> 16，用 64 位中间量避免溢出；负值走除法而非右移（右移负数是实现定义行为）。
[[nodiscard]] constexpr Fixed16 fixed_mul(Fixed16 a, Fixed16 b) noexcept {
    const std::int64_t product = static_cast<std::int64_t>(a) * static_cast<std::int64_t>(b);
    const std::int64_t rounded = product + (product >= 0 ? 32768 : -32768);
    const std::int64_t result = rounded / 65536;
    if (result > INT32_MAX) return INT32_MAX;
    if (result < INT32_MIN) return INT32_MIN;
    return static_cast<Fixed16>(result);
}

// (a << 16) / b；b == 0 返回 fallback（定点里没有 inf/NaN）。
[[nodiscard]] constexpr Fixed16 fixed_div(Fixed16 a, Fixed16 b, Fixed16 fallback = 0) noexcept {
    if (b == 0) return fallback;
    const std::int64_t result = (static_cast<std::int64_t>(a) * 65536) / static_cast<std::int64_t>(b);
    if (result > INT32_MAX) return INT32_MAX;
    if (result < INT32_MIN) return INT32_MIN;
    return static_cast<Fixed16>(result);
}

[[nodiscard]] constexpr Fixed16 fixed_lerp(Fixed16 a, Fixed16 b, Fixed16 t) noexcept {
    return a + fixed_mul(b - a, t);
}

[[nodiscard]] constexpr Fixed16 fixed_abs(Fixed16 v) noexcept {
    return v < 0 ? static_cast<Fixed16>(-v) : v;
}

// ── 深度键 ────────────────────────────────────────────────────────────────
// NDC 深度 [-1, 1] -> [0, 65535]。越界饱和；结果是整数，深度测试只比整数。
[[nodiscard]] constexpr std::uint16_t depth_key(double ndc) noexcept {
    if (!(ndc == ndc)) return 0;                  // NaN
    double unit = (ndc + 1.0) * 0.5;
    if (unit <= 0.0) return 0;
    if (unit >= 1.0) return 65535;
    const double scaled = unit * 65535.0;
    return static_cast<std::uint16_t>(scaled + 0.5);
}

// 已经是 [0,1] 的单位深度（shadow map / depth grid 的归一化值）。
[[nodiscard]] constexpr std::uint16_t depth_key_unit(double unit_depth) noexcept {
    if (!(unit_depth == unit_depth)) return 0;
    if (unit_depth <= 0.0) return 0;
    if (unit_depth >= 1.0) return 65535;
    const double scaled = unit_depth * 65535.0;
    return static_cast<std::uint16_t>(scaled + 0.5);
}

// 深度键 -> [0,1]。
[[nodiscard]] constexpr double depth_key_to_unit(std::uint16_t key) noexcept {
    return static_cast<double>(key) / 65535.0;
}

}  // namespace termchart::math::scalar

#endif  // TERMCHART_MATH_SCALAR_FIXED_POINT_HPP
