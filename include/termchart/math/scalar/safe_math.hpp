// math/scalar/safe_math.hpp —— 饱和转换、溢出检查、NaN/Inf 扫描、Kahan 求和（header-only）
//
// 结构文档 8.1 / 8.2 的统一入口：库内所有"窄化"与"尺寸乘法"都必须走这里，
// 不许裸 static_cast<double> -> int，也不许 n*m*k 直接相乘。
//
// 失败语义（8.4）：不抛异常、不改入参，返回 false 并（可选）给出首个越界下标。
// 入参扫描一律只读——"失败不改入参"是强异常安全的底线。
#ifndef TERMCHART_MATH_SCALAR_SAFE_MATH_HPP
#define TERMCHART_MATH_SCALAR_SAFE_MATH_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <type_traits>

namespace termchart::math::scalar {

// 坐标量级上限（8.1）：|x| > 1e7 视为错误，避免 float 精度耗尽后静默失真。
inline constexpr double kMaxCoordinateMagnitude = 1e7;

// 超过这个项数的累加建议用 KahanSum（8.1）。
inline constexpr std::size_t kKahanThreshold = 1000000;

// ── 饱和窄化 ──────────────────────────────────────────────────────────────
// 浮点 -> 整型：四舍五入（远离零）后夹到目标类型端点；NaN -> 0。
// 浮点 -> 浮点：直接转换（范围天然兼容）。
template <class T>
[[nodiscard]] constexpr T saturate_cast(double v) noexcept {
    if constexpr (std::is_integral_v<T>) {
        if (!(v == v)) return T{};
        constexpr double lo = static_cast<double>(std::numeric_limits<T>::min());
        constexpr double hi = static_cast<double>(std::numeric_limits<T>::max());
        if (v <= lo) return std::numeric_limits<T>::min();
        if (v >= hi) return std::numeric_limits<T>::max();
        return static_cast<T>(v >= 0.0 ? v + 0.5 : v - 0.5);
    } else {
        return static_cast<T>(v);
    }
}

// ── 尺寸算术溢出检查 ──────────────────────────────────────────────────────
[[nodiscard]] constexpr bool checked_mul(std::size_t a, std::size_t b, std::size_t& out) noexcept {
    if (a != 0 && b > std::numeric_limits<std::size_t>::max() / a) return false;
    out = a * b;
    return true;
}

[[nodiscard]] constexpr bool checked_add(std::size_t a, std::size_t b, std::size_t& out) noexcept {
    if (b > std::numeric_limits<std::size_t>::max() - a) return false;
    out = a + b;
    return true;
}

// n 维尺寸乘积；任一维为 0 时乘积为 0（合法），溢出返回 false。
[[nodiscard]] constexpr bool checked_mul_all(std::span<const std::size_t> dims,
                                             std::size_t& out) noexcept {
    std::size_t acc = 1;
    for (const std::size_t d : dims) {
        if (!checked_mul(acc, d, acc)) return false;
    }
    out = acc;
    return true;
}

// ── 有限性 / 量级扫描 ────────────────────────────────────────────────────
[[nodiscard]] inline bool all_finite(std::span<const double> values) noexcept {
    for (const double v : values) {
        if (!std::isfinite(v)) return false;
    }
    return true;
}

// 检出 NaN/Inf 即失败，并给出首个越界下标（不做任何修改）。
[[nodiscard]] inline bool sanitize(std::span<const double> values,
                                   std::size_t* first_bad = nullptr) noexcept {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (!std::isfinite(values[i])) {
            if (first_bad != nullptr) *first_bad = i;
            return false;
        }
    }
    return true;
}

// 坐标量级检查：|x| > 1e7 即失败，并给出首个越界下标。
[[nodiscard]] inline bool within_bounds(std::span<const double> values,
                                        double bound = kMaxCoordinateMagnitude,
                                        std::size_t* first_bad = nullptr) noexcept {
    for (std::size_t i = 0; i < values.size(); ++i) {
        const double v = values[i];
        if (!(v >= -bound && v <= bound)) {  // NaN 也落进失败分支
            if (first_bad != nullptr) *first_bad = i;
            return false;
        }
    }
    return true;
}

// 非规格化数在累加前归零（8.1）：它们会拖慢 x86 直到不开 FTZ 就没有 SIMD。
[[nodiscard]] inline double flush_denormal(double v) noexcept {
    return std::fpclassify(v) == FP_SUBNORMAL ? 0.0 : v;
}

// ── Kahan 补偿求和 ──────────────────────────────────────────────────────
struct KahanSum {
    double sum = 0.0;
    double compensation = 0.0;

    constexpr void add(double v) noexcept {
        const double y = v - compensation;
        const double t = sum + y;
        compensation = (t - sum) - y;
        sum = t;
    }
    [[nodiscard]] constexpr double value() const noexcept { return sum; }
    constexpr void reset() noexcept { sum = 0.0; compensation = 0.0; }
};

[[nodiscard]] inline double kahan_sum(std::span<const double> values) noexcept {
    KahanSum acc;
    for (const double v : values) acc.add(v);
    return acc.value();
}

// ── 定点深度键的整数比较（8.6：golden 只比整数） ─────────────────────────
[[nodiscard]] constexpr bool depth_less(std::uint16_t a, std::uint16_t b) noexcept { return a < b; }
[[nodiscard]] constexpr bool depth_lequal(std::uint16_t a, std::uint16_t b) noexcept { return a <= b; }

}  // namespace termchart::math::scalar

#endif  // TERMCHART_MATH_SCALAR_SAFE_MATH_HPP
