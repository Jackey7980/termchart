// math/scalar/easing.hpp —— 缓动曲线族（纯数学，无状态）
//
// 位置：结构文档 3.2 归入 scalar/。缓动只依赖标量比较与乘法，没有任何时间/IO
// 语义，属于纯数学；消费方 `chart`(L12) / `app`(L20) 都在 L1 之上，正向依赖合法。
// `app::Easing` / `app::ease` 保留同名别名转发，旧调用点不需要改命名空间。
//
// 口径（style-motion-linkage 设计 v0.5 §6.2，替换旧"7 条、刻意不带
// Back/Elastic"的口径）：
//   * **63 条内置** = 10 个基函数（Sine/Quad/Cubic/Quart/Quint/Expo/Circ/
//     Back/Elastic/Bounce 的 In 版）+ 1 个方向变换（out/inout）+ 1 个钳位。
//     Sextic..Decic 与 Power 是幂族（M1 poly 连乘），Smoothstep / Hermite /
//     CatmullRom / Logistic / Gaussian 直接写闭式（§6.2 允许）；**不写 63
//     份公式**——方向族全部经同一个变换器生成。
//   * Back / Elastic / DoubleBack / Anticipate / Overshoot / Spring 的原始
//     曲线越出 [0,1]（越格手感），输出**钳位到 [0,1]**（§6.2 输出口径 /
//     R4）；越格表达改由元素级 amplitude 承担，不由曲线输出越界。
//   * 输入 t 与输出都在 [0,1]；ease() 先把 t 钳位到 [0,1] 再过曲线；
//     非有限 t（NaN/Inf）不可比较，一律视为界外 → 0。
#ifndef TERMCHART_MATH_SCALAR_EASING_HPP
#define TERMCHART_MATH_SCALAR_EASING_HPP

#include <cmath>
#include <cstdint>

#include "termchart/export.hpp"

namespace termchart::math {

// 63 条内置缓动。前 49 条 = Linear + 16 个方向族（Sine..Power × In/Out/InOut），
// 后 14 条 = Smoothstep / Smootherstep / Parabolic(In/Out) / Logistic /
// Gaussian / Hermite / CatmullRom / Step / Impulse / DoubleBack / Anticipate /
// Overshoot / Spring（§6.2 表逐条对应）。
enum class Easing : std::uint8_t {
    Linear,
    // 10 个基函数的方向族（基函数取 In 版，Out/InOut 经同一变换器生成）。
    EaseInSine,
    EaseOutSine,
    EaseInOutSine,
    EaseInQuad,
    EaseOutQuad,
    EaseInOutQuad,
    EaseInCubic,
    EaseOutCubic,
    EaseInOutCubic,
    EaseInQuart,
    EaseOutQuart,
    EaseInOutQuart,
    EaseInQuint,
    EaseOutQuint,
    EaseInOutQuint,
    EaseInSextic,
    EaseOutSextic,
    EaseInOutSextic,
    EaseInSeptic,
    EaseOutSeptic,
    EaseInOutSeptic,
    EaseInOctic,
    EaseOutOctic,
    EaseInOutOctic,
    EaseInNonic,
    EaseOutNonic,
    EaseInOutNonic,
    EaseInDecic,
    EaseOutDecic,
    EaseInOutDecic,
    EaseInExpo,
    EaseOutExpo,
    EaseInOutExpo,
    EaseInCirc,
    EaseOutCirc,
    EaseInOutCirc,
    EaseInBack,
    EaseOutBack,
    EaseInOutBack,
    EaseInElastic,
    EaseOutElastic,
    EaseInOutElastic,
    EaseInBounce,
    EaseOutBounce,
    EaseInOutBounce,
    EaseInPower,
    EaseOutPower,
    EaseInOutPower,
    // 独立条目（§6.2 表后半）。
    Smoothstep,
    Smootherstep,
    EaseInParabolic,
    EaseOutParabolic,
    Logistic,
    Gaussian,
    Hermite,
    CatmullRom,
    Step,
    Impulse,
    DoubleBack,
    Anticipate,
    Overshoot,
    SpringCurve,
};

// 缓动映射：t 会被钳位；输出在 [0,1]（越格族钳位，见文件头口径）。
[[nodiscard]] TERMCHART_API double ease(Easing easing, double t) noexcept;

/// §14.1 统一入口别名：与 ease() 同一实现；新代码读 eval，旧调用点不用改。
[[nodiscard]] inline double eval(Easing easing, double t) noexcept {
    return ease(easing, t);
}

// ── 基函数（In 版 / Bounce 取 Out 版）。公开 inline，供 ease() 的方向变换
// 与单测的"方向变换正确性"直接比对；签名稳定，语义见各注释。────────────────
/// Sine In 基函数：1 − cos(πt/2)。
[[nodiscard]] inline double ease_in_sine(double t) noexcept {
    return 1.0 - std::cos(t * 1.5707963267948966);  // 1 - cos(πt/2)
}
/// Quad In 基函数：t²。
[[nodiscard]] inline double ease_in_quad(double t) noexcept {
    return t * t;
}
/// Cubic In 基函数：t³。
[[nodiscard]] inline double ease_in_cubic(double t) noexcept {
    return t * t * t;
}
/// Quart In 基函数：t⁴。
[[nodiscard]] inline double ease_in_quart(double t) noexcept {
    return t * t * t * t;
}
/// Quint In 基函数：t⁵。
[[nodiscard]] inline double ease_in_quint(double t) noexcept {
    return t * t * t * t * t;
}
// Expo In：2^(10t-10)。t=0 时是 2^-10 ≈ 0.000976（easings.net 口径，非 0）；
// t=0 归 0 是本库边界口径（进度 0 必须全隐）。
/// Expo In 基函数：2^(10t−10)。
[[nodiscard]] inline double ease_in_expo(double t) noexcept {
    return t <= 0.0 ? 0.0 : std::exp2(10.0 * t - 10.0);
}
/// Circ In 基函数：1 − √(1−t²)。
[[nodiscard]] inline double ease_in_circ(double t) noexcept {
    return 1.0 - std::sqrt(1.0 - t * t);
}
// Back In：c3·t³ − c1·t²，c1 = 1.70158（Penner 口径），原始值会到负侧。
/// Back In 基函数：c3·t³ − c1·t²（c1 = 1.70158）。
[[nodiscard]] inline double ease_in_back(double t) noexcept {
    constexpr double kC1 = 1.70158;
    constexpr double kC3 = kC1 + 1.0;
    return kC3 * t * t * t - kC1 * t * t;
}
// Elastic In：指数衰减 × 正弦（相位 2π/3 口径），原始值会越界。
/// Elastic In 基函数：指数衰减 × 正弦。
[[nodiscard]] inline double ease_in_elastic(double t) noexcept {
    constexpr double kC4 = 6.283185307179586 / 3.0;  // 2π/3
    if (t <= 0.0) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    return -std::exp2(10.0 * t - 10.0) * std::sin((t * 10.0 - 10.75) * kC4);
}
// Bounce Out（Bounce 族的基函数按 out 形式定义最自然；in = 1 - out(1-t)）。
/// Bounce Out 基函数：分段抛物线（bounce 族按 out 定义最自然）。
[[nodiscard]] inline double ease_out_bounce(double t) noexcept {
    constexpr double kN1 = 7.5625;
    constexpr double kD1 = 2.75;
    if (t < 1.0 / kD1) {
        return kN1 * t * t;
    }
    if (t < 2.0 / kD1) {
        t -= 1.5 / kD1;
        return kN1 * t * t + 0.75;
    }
    if (t < 2.5 / kD1) {
        t -= 2.25 / kD1;
        return kN1 * t * t + 0.9375;
    }
    t -= 2.625 / kD1;
    return kN1 * t * t + 0.984375;
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_SCALAR_EASING_HPP
