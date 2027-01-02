// math/scalar/easing.cpp —— 缓动曲线实现（自 app/animation.cpp 下沉，行为逐字不变）
//
// v0.5 §6.2 扩到 63 条：**10 个基函数 + 1 个方向变换 + 1 个钳位**（§4.2），
// 不写 63 份公式。方向族成员一律由 ease_in_<基函数> 经 out/inout 变换器
// 生成；幂族（Sextic..Decic / Power）走 M1 poly 的连乘；Spring 用
// math/scalar/bezier.hpp 的三支解析解。
#include "termchart/math/scalar/easing.hpp"

#include <cmath>

#include "termchart/math/scalar/bezier.hpp"
#include "termchart/math/scalar/poly.hpp"

namespace termchart::math {
namespace {

// 方向变换（§4.2，唯一一份）：
//   out(f)(t)   = 1 − f(1−t)
//   inout(f)(t) = t<0.5 ? f(2t)/2 : 1 − f(2−2t)/2
using EaseFn = double (*)(double);

double transform_out(EaseFn f, double t) noexcept {
    return 1.0 - f(1.0 - t);
}

double transform_inout(EaseFn f, double t) noexcept {
    return t < 0.5 ? f(2.0 * t) / 2.0 : 1.0 - f(2.0 - 2.0 * t) / 2.0;
}

// 幂族 In：t^n（Sextic..Decic / Power），n 为整数次幂，走 M1 连乘。
double power_in(double t, unsigned n) noexcept {
    return ipow(t, n);
}
double power_out(double t, unsigned n) noexcept {
    return 1.0 - ipow(1.0 - t, n);
}
double power_inout(double t, unsigned n) noexcept {
    return t < 0.5 ? power_in(t * 2.0, n) / 2.0 : 1.0 - power_in(2.0 - 2.0 * t, n) / 2.0;
}

// 越格族输出钳位（§6.2 输出口径 / R4：越格手感走元素级 amplitude）。
double clamp01(double v) noexcept {
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

// "动画十二法则"口径的 Back 基函数：预动/冲出量 c1 = 2.0（比 Penner 的
// 1.70158 更夸张，专门供 Anticipate / Overshoot / DoubleBack 使用）。
double ease_in_back_c2(double t) noexcept {
    constexpr double kC1 = 2.0;
    constexpr double kC3 = kC1 + 1.0;
    return kC3 * t * t * t - kC1 * t * t;
}

}  // namespace

double ease(Easing easing, double t) noexcept {
    if (!std::isfinite(t)) {
        return 0.0;  // NaN/Inf 不可比较，视为界外。
    }
    // 就地钳位：math(1) 与 util(1) 同层，不能 include util/math.hpp 的 clamp，
    // 这里三行写法与 util::clamp 语义完全一致。
    const double x = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    switch (easing) {
        case Easing::Linear:
            return x;
        // ── Sine ──
        case Easing::EaseInSine:
            return ease_in_sine(x);
        case Easing::EaseOutSine:
            return transform_out(ease_in_sine, x);
        case Easing::EaseInOutSine:
            return transform_inout(ease_in_sine, x);
        // ── Quad / Cubic / Quart / Quint（基函数直接给出 In 版）──
        case Easing::EaseInQuad:
            return ease_in_quad(x);
        case Easing::EaseOutQuad:
            return transform_out(ease_in_quad, x);
        case Easing::EaseInOutQuad:
            return transform_inout(ease_in_quad, x);
        case Easing::EaseInCubic:
            return ease_in_cubic(x);
        case Easing::EaseOutCubic:
            return transform_out(ease_in_cubic, x);
        case Easing::EaseInOutCubic:
            return transform_inout(ease_in_cubic, x);
        case Easing::EaseInQuart:
            return ease_in_quart(x);
        case Easing::EaseOutQuart:
            return transform_out(ease_in_quart, x);
        case Easing::EaseInOutQuart:
            return transform_inout(ease_in_quart, x);
        case Easing::EaseInQuint:
            return ease_in_quint(x);
        case Easing::EaseOutQuint:
            return transform_out(ease_in_quint, x);
        case Easing::EaseInOutQuint:
            return transform_inout(ease_in_quint, x);
        // ── Sextic..Decic（t^6..t^10，M1 连乘）──
        case Easing::EaseInSextic:
            return power_in(x, 6);
        case Easing::EaseOutSextic:
            return power_out(x, 6);
        case Easing::EaseInOutSextic:
            return power_inout(x, 6);
        case Easing::EaseInSeptic:
            return power_in(x, 7);
        case Easing::EaseOutSeptic:
            return power_out(x, 7);
        case Easing::EaseInOutSeptic:
            return power_inout(x, 7);
        case Easing::EaseInOctic:
            return power_in(x, 8);
        case Easing::EaseOutOctic:
            return power_out(x, 8);
        case Easing::EaseInOutOctic:
            return power_inout(x, 8);
        case Easing::EaseInNonic:
            return power_in(x, 9);
        case Easing::EaseOutNonic:
            return power_out(x, 9);
        case Easing::EaseInOutNonic:
            return power_inout(x, 9);
        case Easing::EaseInDecic:
            return power_in(x, 10);
        case Easing::EaseOutDecic:
            return power_out(x, 10);
        case Easing::EaseInOutDecic:
            return power_inout(x, 10);
        // ── Expo（基函数含 t=0 归 0 的边界口径）──
        case Easing::EaseInExpo:
            return ease_in_expo(x);
        case Easing::EaseOutExpo:
            return x >= 1.0 ? 1.0 : 1.0 - std::exp2(-10.0 * x);
        case Easing::EaseInOutExpo:
            if (x <= 0.0) {
                return 0.0;
            }
            if (x >= 1.0) {
                return 1.0;
            }
            return x < 0.5 ? std::exp2(20.0 * x - 10.0) / 2.0
                           : 1.0 - std::exp2(-20.0 * x + 10.0) / 2.0;
        // ── Circ ──
        case Easing::EaseInCirc:
            return ease_in_circ(x);
        case Easing::EaseOutCirc:
            return transform_out(ease_in_circ, x);
        case Easing::EaseInOutCirc:
            return transform_inout(ease_in_circ, x);
        // ── Back（钳位族）──
        case Easing::EaseInBack:
            return clamp01(ease_in_back(x));
        case Easing::EaseOutBack:
            return clamp01(transform_out(ease_in_back, x));
        case Easing::EaseInOutBack:
            return clamp01(transform_inout(ease_in_back, x));
        // ── Elastic（钳位族）──
        case Easing::EaseInElastic:
            return clamp01(ease_in_elastic(x));
        case Easing::EaseOutElastic:
            return clamp01(transform_out(ease_in_elastic, x));
        case Easing::EaseInOutElastic:
            return clamp01(transform_inout(ease_in_elastic, x));
        // ── Bounce（基函数是 Out 形式）──
        case Easing::EaseInBounce:
            return 1.0 - ease_out_bounce(1.0 - x);
        case Easing::EaseOutBounce:
            return ease_out_bounce(x);
        case Easing::EaseInOutBounce:
            return x < 0.5 ? (1.0 - ease_out_bounce(1.0 - 2.0 * x)) / 2.0
                           : (1.0 + ease_out_bounce(2.0 * x - 1.0)) / 2.0;
        // ── Power（n=2 默认口径，与 Quad 同式；运行时变档见 bezier.hpp 的
        //    Power 参数化）──
        case Easing::EaseInPower:
            return power_in(x, 2);
        case Easing::EaseOutPower:
            return power_out(x, 2);
        case Easing::EaseInOutPower:
            return power_inout(x, 2);
        // ── 独立条目 ──
        case Easing::Smoothstep:
            return x * x * (3.0 - 2.0 * x);  // 3t² − 2t³
        case Easing::Smootherstep:
            return x * x * x * (x * (x * 6.0 - 15.0) + 10.0);  // 6t⁵ − 15t⁴ + 10t³
        case Easing::EaseInParabolic:
            // 2t² 在 t=1 时到 2（公式两端越界，§6.2 表标 [0,1] 的统一输出
            // 口径）→ 归入钳位族：中段斜率 2 的抛物线手感保留，越界段钳回。
            return clamp01(2.0 * x * x);
        case Easing::EaseOutParabolic:
            // 1 − 2(1−t)² 在 t=0 时到 −1，同上钳位。
            return clamp01(1.0 - 2.0 * (1.0 - x) * (1.0 - x));
        case Easing::Logistic: {
            // 1/(1+e^{-k(t-1/2)})，k=10；按端点值归一到 [0,1]（§6.2"归一化"）。
            constexpr double kK = 10.0;
            const double raw0 = 1.0 / (1.0 + std::exp(kK * 0.5));
            const double raw1 = 1.0 / (1.0 + std::exp(-kK * 0.5));
            const double raw = 1.0 / (1.0 + std::exp(-kK * (x - 0.5)));
            return (raw - raw0) / (raw1 - raw0);
        }
        case Easing::Gaussian: {
            // 1 − e^{-k t²}，k=4；G(0)=0，按 G(1) 归一到 [0,1]（§6.2"归一化"）。
            constexpr double kK = 4.0;
            const double peak = 1.0 - std::exp(-kK);
            return (1.0 - std::exp(-kK * x * x)) / peak;
        }
        case Easing::Hermite:
            // 三次 Hermite 值基 h01 = 3t²−2t³（与 Smoothstep 同式、口径独立
            // 单列，见 §6.2 表；CSS cubic-bezier(0.4,0,0.2,1) 即此曲线）。
            return x * x * (3.0 - 2.0 * x);
        case Easing::CatmullRom:
            // Catmull-Rom 段、端点切线钳位（m0=m1=0）→ 与 h01 同式。
            return x * x * (3.0 - 2.0 * x);
        case Easing::Step:
            return x < 0.5 ? 0.0 : 1.0;  // 阶梯 {0,1}（§6.2 表口径）
        case Easing::Impulse:
            return std::sin(3.14159265358979323846 * x);  // 单峰脉冲：去程+回程
        case Easing::DoubleBack:
            // 两段 Back 串联：前半 Back-In 到中点、后半 Back-Out 回稳；
            // 0.5 处连续（back_in(1)=1），端点 f(0)=0、f(1)=1。钳位族。
            return clamp01(x < 0.5 ? ease_in_back_c2(2.0 * x) * 0.5
                                   : 0.5 + transform_out(ease_in_back_c2, 2.0 * x - 1.0) * 0.5);
        case Easing::Anticipate:
            // 反向预动后冲出（动画十二法则）：预动量取 c1=2.0（比 Penner 的
            // 1.70158 更夸张，区别于 EaseInBack 的口径）。钳位族。
            return clamp01(ease_in_back_c2(x));
        case Easing::Overshoot:
            // 冲出后回稳（十二法则口径，c1=2.0，区别于 EaseOutBack）。钳位族。
            return clamp01(transform_out(ease_in_back_c2, x));
        case Easing::SpringCurve:
            // 解析解采样成曲线（默认参数 170/26/1，§6.3 Spring 默认值）。钳位族。
            return clamp01(eval(Spring{}, x));
    }
    return x;
}

}  // namespace termchart::math
