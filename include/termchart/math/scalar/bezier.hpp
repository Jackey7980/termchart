// math/scalar/bezier.hpp —— 参数化缓动的纯数学内核（§6.3 / §14.1）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：CubicBezier /
// Steps / Spring / Keyframe 的求值归 math（"不依赖 scene/animation"），
// Power / Damped / Ramp / TableEasing 四个参数化族的数据结构也在此文件，
// 求值同样是纯函数——组合层 animation/easing_dispatch.hpp 只做 variant
// 分发与 [0,1] 钳位，不写任何公式。
//
// 内核依赖（§4.2）：M1 poly（多项式）、M2/M3 exponential（阻尼）、
// M4 roots/solve（单调求根）。
//
// 口径：本文件的 eval 返回**原始曲线值**（可能超出 [0,1]，如 Spring 的
// 过冲段）；钳位契约由 animation::apply_easing 统一执行（§6.2 输出口径）。
#ifndef TERMCHART_MATH_SCALAR_BEZIER_HPP
#define TERMCHART_MATH_SCALAR_BEZIER_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/roots/solve.hpp"
#include "termchart/math/scalar/exponential.hpp"
#include "termchart/math/scalar/poly.hpp"

namespace termchart::math {

// ── Cubic-Bezier（css cubic-bezier(x1,y1,x2,y2) 同口径）─────────────────────
struct CubicBezier {
    double x1 = 0.25;   /// 第一控制点 x（∈[0,1]，保证 x(u) 单调可反解）
    double y1 = 0.1;    /// 第一控制点 y
    double x2 = 0.25;   /// 第二控制点 x（∈[0,1]）
    double y2 = 1.0;    /// 第二控制点 y
};

// Bernstein 基：P(u) = 3(1-u)²u·P1 + 3(1-u)u²·P2 + u³（P0=0、P3=1）。
[[nodiscard]] inline double bezier_component(double p1, double p2, double u) noexcept {
    const double v = 1.0 - u;
    return 3.0 * v * v * u * p1 + 3.0 * v * u * u * p2 + u * u * u;
}

/// 求值：反解 x(u)=t 得 u，再取 y(u)；t 钳位 [0,1]。
[[nodiscard]] inline double eval(const CubicBezier& b, double t) noexcept {
    if (!(t > 0.0)) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    const double x1 = b.x1 < 0.0 ? 0.0 : (b.x1 > 1.0 ? 1.0 : b.x1);
    const double x2 = b.x2 < 0.0 ? 0.0 : (b.x2 > 1.0 ? 1.0 : b.x2);
    auto px = [&x1, &x2](double u) { return bezier_component(x1, x2, u); };
    auto dpx = [&x1, &x2](double u) {
        const double v = 1.0 - u;
        // d/du [3v²u·x1 + 3vu²·x2 + u³]
        return 3.0 * v * (v - 2.0 * u) * x1 + 3.0 * u * (2.0 * v - u) * x2 + 3.0 * u * u;
    };
    // M4：x(u) 单调（x1,x2 ∈ [0,1] 时），牛顿 3 次起步 + 二分兜底。
    const double u = solve_monotonic(px, dpx, t, 0.0, 1.0);
    if (!std::isfinite(u)) {
        return t;  // 区间异常的兜底：退化为线性（不静默给错误值）
    }
    return bezier_component(b.y1, b.y2, u);
}

// ── Steps（css steps(n, jump) 同口径，三档 jump）───────────────────────────
enum class StepJump : std::uint8_t {
    End,   // 时段末跳：f = floor(t·n)/n，f(0)=0、f(1)=1
    None,  // 首末不跳：f = floor(t·(n-1))/(n-1)
    Both,  // 首末都跳：f = (floor(t·n)+1)/(n+1)
};

/// Steps：css steps(n, jump) 同口径的阶梯缓动。
struct Steps {
    int n = 4;  /// 段数（≥1）；三档 jump 语义见 StepJump
    StepJump jump = StepJump::End;  /// 端点跳变口径（End / None / Both）
};

/// 求值：n 段阶梯，三档 jump 见 StepJump。
[[nodiscard]] inline double eval(const Steps& s, double t) noexcept {
    if (!(t > 0.0)) {
        return s.jump == StepJump::End ? 0.0 : (s.jump == StepJump::Both ? 1.0 / (s.n + 1) : 0.0);
    }
    if (t >= 1.0) {
        return 1.0;
    }
    const int n = s.n < 1 ? 1 : s.n;
    switch (s.jump) {
        case StepJump::End:
            return static_cast<double>(static_cast<int>(t * n)) / static_cast<double>(n);
        case StepJump::None:
            return static_cast<double>(static_cast<int>(t * (n - 1))) /
                   static_cast<double>(n - 1 < 1 ? 1 : n - 1);
        case StepJump::Both:
            return static_cast<double>(static_cast<int>(t * n) + 1) /
                   static_cast<double>(n + 1);
    }
    return t;
}

// ── Spring：三支解析解（欠阻尼 / 临界 / 过阻尼），无迭代、确定性（§9.4）──────
struct Spring {
    double stiffness = 170.0;  /// 弹簧刚度 k（>0）
    double damping = 26.0;     /// 阻尼系数 c（ζ = c / 2√(km)）
    double mass = 1.0;         /// 质量 m（>0）
};

// y(τ)：当前离目标的差，y(0)=1、y'(0)=0（初速为零的到站过程）。
//   欠阻尼 ζ<1： y = e^{-ζω0τ}·(cos(ωd τ) + (ζω0/ωd)·sin(ωd τ))
//   临界   ζ=1： y = e^{-ω0τ}·(1 + ω0τ)
//   过阻尼 ζ>1： y = (r2·e^{r1τ} − r1·e^{r2τ})/(r2−r1)
/// 离目标的差 y(τ)（y(0)=1、y(0)=0 导数），三支解析解按 ζ 分派。
[[nodiscard]] inline double spring_distance(double omega0, double zeta, double tau) noexcept {
    if (zeta < 1.0) {
        const double wd = omega0 * std::sqrt(1.0 - zeta * zeta);
        return damped_envelope(omega0, zeta, tau) *
               (std::cos(wd * tau) + (zeta * omega0 / wd) * std::sin(wd * tau));
    }
    if (zeta == 1.0) {
        return std::exp(-omega0 * tau) * (1.0 + omega0 * tau);
    }
    const double s = std::sqrt(zeta * zeta - 1.0);
    const double r1 = omega0 * (-zeta + s);
    const double r2 = omega0 * (-zeta - s);
    return (r2 * std::exp(r1 * tau) - r1 * std::exp(r2 * tau)) / (r2 - r1);
}

/// 求值：把物理时间归一到 settle 包络后采样解析解；t≥1 强制到站。
[[nodiscard]] inline double eval(const Spring& sp, double t) noexcept {
    if (!(t > 0.0)) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    const double m = sp.mass > 0.0 ? sp.mass : 1.0;
    const double k = sp.stiffness > 0.0 ? sp.stiffness : 1.0;
    const double c = sp.damping;
    const double omega0 = std::sqrt(k / m);
    const double zeta = c / (2.0 * std::sqrt(k * m));
    // 时间归一：包络衰减到 e^{-5}（≈0.7%）的时长作为进度 1 的物理时刻，
    // 使曲线在 [0,1] 内走完整段到站过程；ζ→0 时退化用 ω0 计时防除零。
    const double settle = 5.0 / (std::max(zeta, 0.05) * omega0);
    const double x = 1.0 - spring_distance(omega0, zeta, t * settle);
    return std::isfinite(x) ? x : 1.0;
}

// ── Keyframe：时间-值控制点，分段线性，端点钳位（调用方保证 points 升序）─────
struct Keyframe {
    std::vector<std::pair<double, double>> points;  /// (t, value) 控制点，调用方保证按 t 升序
};

/// 求值：分段线性 + 端点钳位。
[[nodiscard]] inline double eval(const Keyframe& kf, double t) noexcept {
    const std::size_t n = kf.points.size();
    if (n == 0) {
        return t;
    }
    if (n == 1 || !(t > kf.points.front().first)) {
        return kf.points.front().second;
    }
    if (t >= kf.points.back().first) {
        return kf.points.back().second;
    }
    std::size_t lo = 0;
    std::size_t hi = n - 1;
    while (hi - lo > 1) {
        const std::size_t mid = (lo + hi) / 2;
        if (kf.points[mid].first <= t) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const auto& a = kf.points[lo];
    const auto& b = kf.points[hi];
    const double dt = b.first - a.first;
    if (dt <= 0.0) {
        return b.second;
    }
    return a.second + (b.second - a.second) * ((t - a.first) / dt);
}

// ── Power：t^n，n 运行时可配（"某次方"家族的统一入口）───────────────────────
struct Power {
    double n= 2.0;  /// 幂指数（>0 缓动、0 恒 1、负退化线性）
};

/// 求值：clamp(t)^n；n=0 恒 1、n<0 退化线性。
[[nodiscard]] inline double eval(const Power& p, double t) noexcept {
    const double x = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    if (p.n == 0.0) {
        return 1.0;
    }
    if (p.n < 0.0) {
        return x;  // 负幂无缓动意义：退化为线性，不静默发散
    }
    return std::pow(x, p.n);
}

// ── Damped：阻尼振荡（相机震动 / 里程碑脉冲的衰减尾巴），包络走 M3 ───────────
struct Damped {
    double omega = 12.0;  /// 固有角频率 ω（>0）
    double zeta = 0.4;    /// 阻尼比 ζ（∈[0,1)，≥1 钳回 0.95）
    double amplitude = 1.0;  /// 幅度（输出钳位在 apply_easing）
};

/// 求值：M3 阻尼正弦包络（f(0)=0，衰减尾巴）。
[[nodiscard]] inline double eval(const Damped& d, double t) noexcept {
    const double x = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    const double zeta = d.zeta < 0.0 ? 0.0 : (d.zeta >= 1.0 ? 0.95 : d.zeta);
    const double omega = d.omega > 0.0 ? d.omega : 1.0;
    return d.amplitude * damped_sin(omega, zeta, x);
}

// ── Ramp：两端驻留（先等、后走、再等），编排层 hold 段的载体 ────────────────
struct Ramp {
    double hold_in = 0.0;   /// 起始驻留时长（归一化）
    double hold_out = 0.0;  /// 结束驻留时长（归一化）
};

/// 求值：两端驻留的线性行进段。
[[nodiscard]] inline double eval(const Ramp& r, double t) noexcept {
    const double x = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    const double in = r.hold_in < 0.0 ? 0.0 : r.hold_in;
    const double out = r.hold_out < 0.0 ? 0.0 : r.hold_out;
    const double denom = 1.0 - in - out;
    if (x <= in) {
        return 0.0;
    }
    if (x >= 1.0 - out) {
        return 1.0;
    }
    if (denom <= 0.0) {
        return x >= 1.0 - out ? 1.0 : 0.0;  // 驻留覆盖全区间：无行进段
    }
    return (x - in) / denom;
}

// ── TableEasing：外部采样表，线性插值 + 端点钳位 ─────────────────────────────
struct TableEasing {
    std::span<const double> samples;  /// 采样值（均匀分布于 [0,1]）
};

/// 求值：均匀采样表的线性插值 + 端点钳位。
[[nodiscard]] inline double eval(const TableEasing& tb, double t) noexcept {
    const std::size_t n = tb.samples.size();
    if (n == 0) {
        return t;
    }
    if (n == 1) {
        return tb.samples[0];
    }
    const double x = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    const double pos = x * static_cast<double>(n - 1);
    const std::size_t i = static_cast<std::size_t>(pos);
    if (i >= n - 1) {
        return tb.samples[n - 1];
    }
    const double frac = pos - static_cast<double>(i);
    return tb.samples[i] + (tb.samples[i + 1] - tb.samples[i]) * frac;
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_SCALAR_BEZIER_HPP
