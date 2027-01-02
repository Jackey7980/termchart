// test_easing_full.cpp —— 63 条缓动的边界 / 钳位 / 单调 / 方向变换回归
//
// 对应 M0 验收（style-motion-linkage 设计 v0.5 §12）：63 条缓动的单调/边界/
// 钳位单测（Back/Elastic 输出必须 ≤1）；Spring 三支解析解比对；8 类参数化。
// 数学口径见 math/scalar/easing.hpp 与 math/scalar/bezier.hpp 的文件头。
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "termchart/animation/easing_dispatch.hpp"
#include "termchart/math/scalar/bezier.hpp"
#include "termchart/math/scalar/easing.hpp"

namespace {

using namespace termchart;
using namespace termchart::math;

// 全部 63 个枚举（顺序与 easing.hpp 一致；缺一条/多一条这里的计数断言会红）。
constexpr Easing kAll[] = {
    Easing::Linear,
    Easing::EaseInSine,    Easing::EaseOutSine,    Easing::EaseInOutSine,
    Easing::EaseInQuad,    Easing::EaseOutQuad,    Easing::EaseInOutQuad,
    Easing::EaseInCubic,   Easing::EaseOutCubic,   Easing::EaseInOutCubic,
    Easing::EaseInQuart,   Easing::EaseOutQuart,   Easing::EaseInOutQuart,
    Easing::EaseInQuint,   Easing::EaseOutQuint,   Easing::EaseInOutQuint,
    Easing::EaseInSextic,  Easing::EaseOutSextic,  Easing::EaseInOutSextic,
    Easing::EaseInSeptic,  Easing::EaseOutSeptic,  Easing::EaseInOutSeptic,
    Easing::EaseInOctic,   Easing::EaseOutOctic,   Easing::EaseInOutOctic,
    Easing::EaseInNonic,   Easing::EaseOutNonic,   Easing::EaseInOutNonic,
    Easing::EaseInDecic,   Easing::EaseOutDecic,   Easing::EaseInOutDecic,
    Easing::EaseInExpo,    Easing::EaseOutExpo,    Easing::EaseInOutExpo,
    Easing::EaseInCirc,    Easing::EaseOutCirc,    Easing::EaseInOutCirc,
    Easing::EaseInBack,    Easing::EaseOutBack,    Easing::EaseInOutBack,
    Easing::EaseInElastic, Easing::EaseOutElastic, Easing::EaseInOutElastic,
    Easing::EaseInBounce,  Easing::EaseOutBounce,  Easing::EaseInOutBounce,
    Easing::EaseInPower,   Easing::EaseOutPower,   Easing::EaseInOutPower,
    Easing::Smoothstep,    Easing::Smootherstep,
    Easing::EaseInParabolic, Easing::EaseOutParabolic,
    Easing::Logistic,      Easing::Gaussian,       Easing::Hermite,
    Easing::CatmullRom,    Easing::Step,           Easing::Impulse,
    Easing::DoubleBack,    Easing::Anticipate,     Easing::Overshoot,
    Easing::SpringCurve,
};

bool is_monotone(Easing e) {
    // 振荡 / 阶梯 / 脉冲 / 复合族不单调，其余全部非降。
    switch (e) {
        case Easing::EaseInBack: case Easing::EaseOutBack: case Easing::EaseInOutBack:
        case Easing::EaseInElastic: case Easing::EaseOutElastic: case Easing::EaseInOutElastic:
        case Easing::EaseInBounce: case Easing::EaseOutBounce: case Easing::EaseInOutBounce:
        case Easing::Step: case Easing::Impulse: case Easing::DoubleBack:
        case Easing::Anticipate: case Easing::Overshoot: case Easing::SpringCurve:
            return false;
        default:
            return true;
    }
}

// 测试内独立参考：spring 离目标的差 y(τ)（三支解析解，按 ζ 分派）。
double spring_y_ref(double omega0, double zeta, double tau) {
    if (zeta < 1.0) {
        const double wd = omega0 * std::sqrt(1.0 - zeta * zeta);
        return std::exp(-zeta * omega0 * tau) *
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

// 测试内独立参考：cubic-bezier 求值（纯二分求 u，不走库的 solve）。
double bezier_ref(double x1, double y1, double x2, double y2, double t) {
    auto comp = [](double p1, double p2, double u) {
        const double v = 1.0 - u;
        return 3.0 * v * v * u * p1 + 3.0 * v * u * u * p2 + u * u * u;
    };
    double lo = 0.0;
    double hi = 1.0;
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (comp(x1, x2, mid) < t) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return comp(y1, y2, 0.5 * (lo + hi));
}

}  // namespace

TEST_CASE("math/easing: 63 条计数齐全") {
    CHECK(std::size(kAll) == 63);
}

TEST_CASE("math/easing: 全体边界（f(0)=0、f(1)=1、越界钳回、非有限 t → 0）") {
    for (const Easing e : kAll) {
        CAPTURE(static_cast<int>(e));
        // f(0)/f(1) 走基函数浮点路径（1−cos(π/2) 型有 1ulp 尾差），用 Approx；
        // 越界 t 钳回端点后允许同样的尾差。
        CHECK(ease(e, 0.0) == doctest::Approx(0.0).epsilon(1e-15));
        // Impulse 是"去程+回程"单峰脉冲（§6.2 表）：f(1)=0 是它的口径，
        // 其余 62 条都是到站型曲线 f(1)=1。
        if (e == Easing::Impulse) {
            CHECK(ease(e, 1.0) == doctest::Approx(0.0).epsilon(1e-12));
        } else {
            CHECK(ease(e, 1.0) == doctest::Approx(1.0).epsilon(1e-15));
        }
        CHECK(ease(e, -1.0) == doctest::Approx(0.0).epsilon(1e-15));
        if (e == Easing::Impulse) {
            CHECK(ease(e, 2.0) == doctest::Approx(0.0).epsilon(1e-12));
        } else {
            CHECK(ease(e, 2.0) == doctest::Approx(1.0).epsilon(1e-15));
        }
        CHECK(ease(e, std::numeric_limits<double>::quiet_NaN()) == 0.0);
        CHECK(ease(e, std::numeric_limits<double>::infinity()) == 0.0);
        // 全程采样：输出必须落在 [0,1]（§6.2 输出口径，越格族钳位）。
        for (int i = 0; i <= 200; ++i) {
            const double t = i / 200.0;
            const double v = ease(e, t);
            const bool in_range = v >= 0.0 && v <= 1.0;
            CHECK_MESSAGE(in_range, "easing out of range at t=", t);
        }
    }
    // Impulse 的峰值在 t=0.5（有去程与回程）。
    CHECK(ease(Easing::Impulse, 0.5) == doctest::Approx(1.0));
}

TEST_CASE("math/easing: 单调族非降、振荡族确有回摆") {
    for (const Easing e : kAll) {
        if (!is_monotone(e)) {
            continue;
        }
        double prev = -1.0;
        for (int i = 0; i <= 100; ++i) {
            const double v = ease(e, i / 100.0);
            CHECK_MESSAGE(v >= prev - 1e-15, "monotone family dips at t=", i / 100.0);
            prev = v;
        }
    }
    // 振荡族确实越出单调：Elastic In 在 t≈0.5 的谷段原始值为负（钳位后为 0）。
    CHECK(ease_in_elastic(0.55) < 0.0);
    CHECK(ease(Easing::EaseInElastic, 0.55) == 0.0);
    // Back In 原始曲线越过下界、Out 原始曲线越过上界；钳位后恒在 [0,1]。
    CHECK(ease_in_back(0.3) < 0.0);
    CHECK(ease(Easing::EaseInBack, 0.3) == 0.0);
    double raw_max = 0.0;
    for (int i = 0; i <= 100; ++i) {
        const double t = i / 100.0;
        raw_max = std::max(raw_max, 1.0 - ease_in_back(1.0 - t));  // EaseOutBack 原始
    }
    CHECK(raw_max > 1.0);
    CHECK(ease(Easing::EaseOutBack, 0.8) <= 1.0);
}

TEST_CASE("math/easing: 方向变换与 10 基函数一致（§4.2 唯一变换器）") {
    for (int i = 0; i <= 100; ++i) {
        const double t = i / 100.0;
        CHECK(ease(Easing::EaseOutSine, t) ==
              doctest::Approx(1.0 - ease_in_sine(1.0 - t)).epsilon(1e-14));
        CHECK(ease(Easing::EaseOutQuad, t) ==
              doctest::Approx(1.0 - ease_in_quad(1.0 - t)).epsilon(1e-14));
        CHECK(ease(Easing::EaseOutCubic, t) ==
              doctest::Approx(1.0 - ease_in_cubic(1.0 - t)).epsilon(1e-14));
        CHECK(ease(Easing::EaseOutQuart, t) ==
              doctest::Approx(1.0 - ease_in_quart(1.0 - t)).epsilon(1e-14));
        CHECK(ease(Easing::EaseOutQuint, t) ==
              doctest::Approx(1.0 - ease_in_quint(1.0 - t)).epsilon(1e-14));
        CHECK(ease(Easing::EaseOutCirc, t) ==
              doctest::Approx(1.0 - ease_in_circ(1.0 - t)).epsilon(1e-14));
        // Back / Elastic 是钳位族（§6.2 输出口径）：方向变换在**原始曲线**上
        // 成立，ease() 的公开值 = 钳位(变换式)——这正是 R4 的验收语义。
        const auto clamp01 = [](double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); };
        CHECK(ease(Easing::EaseOutBack, t) ==
              doctest::Approx(clamp01(1.0 - ease_in_back(1.0 - t))).epsilon(1e-14));
        const double inout_back =
            t < 0.5 ? ease_in_back(2.0 * t) / 2.0 : 1.0 - ease_in_back(2.0 - 2.0 * t) / 2.0;
        CHECK(ease(Easing::EaseInOutBack, t) == doctest::Approx(clamp01(inout_back)).epsilon(1e-14));
        const double inout_sine =
            t < 0.5 ? ease_in_sine(2.0 * t) / 2.0 : 1.0 - ease_in_sine(2.0 - 2.0 * t) / 2.0;
        CHECK(ease(Easing::EaseInOutSine, t) == doctest::Approx(inout_sine).epsilon(1e-14));
        const double inout_cubic =
            t < 0.5 ? ease_in_cubic(2.0 * t) / 2.0 : 1.0 - ease_in_cubic(2.0 - 2.0 * t) / 2.0;
        CHECK(ease(Easing::EaseInOutCubic, t) == doctest::Approx(inout_cubic).epsilon(1e-14));
    }
}

TEST_CASE("math/easing: 幂族（Sextic..Decic）与 M1 连乘一致") {
    for (int i = 0; i <= 50; ++i) {
        const double t = i / 50.0;
        CHECK(ease(Easing::EaseInSextic, t) == doctest::Approx(ipow(t, 6)).epsilon(1e-15));
        CHECK(ease(Easing::EaseInDecic, t) == doctest::Approx(ipow(t, 10)).epsilon(1e-15));
        CHECK(ease(Easing::EaseOutDecic, t) ==
              doctest::Approx(1.0 - ipow(1.0 - t, 10)).epsilon(1e-15));
    }
}

TEST_CASE("math/easing: 独立条目的已知点") {
    CHECK(ease(Easing::Smoothstep, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::Smootherstep, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::EaseInParabolic, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::Hermite, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::CatmullRom, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::Step, 0.49) == 0.0);
    CHECK(ease(Easing::Step, 0.51) == 1.0);
    CHECK(ease(Easing::Impulse, 0.5) == doctest::Approx(1.0));
    CHECK(ease(Easing::Impulse, 0.0) == doctest::Approx(0.0));
    CHECK(ease(Easing::Impulse, 1.0) == doctest::Approx(0.0));
    // Logistic / Gaussian：端点归一后 f(0)=0、f(1)=1。
    CHECK(ease(Easing::Logistic, 0.0) == doctest::Approx(0.0).epsilon(1e-12));
    CHECK(ease(Easing::Logistic, 1.0) == doctest::Approx(1.0).epsilon(1e-12));
    CHECK(ease(Easing::Gaussian, 0.0) == 0.0);
    CHECK(ease(Easing::Gaussian, 1.0) == doctest::Approx(1.0).epsilon(1e-12));
    // DoubleBack：0.5 处连续、两段 Back 串联。
    CHECK(ease(Easing::DoubleBack, 0.5) == doctest::Approx(0.5));
    CHECK(ease(Easing::DoubleBack, 0.0) == doctest::Approx(0.0));
    CHECK(ease(Easing::DoubleBack, 1.0) == doctest::Approx(1.0));
}

TEST_CASE("math/spring: 三支解析解与独立参考逐点比对") {
    struct Case {
        double stiffness;
        double damping;
        double mass;
        const char* name;
    };
    const Case cases[] = {
        {100.0, 5.0, 1.0, "欠阻尼 ζ=0.25"},
        {170.0, 26.0, 1.0, "默认档 ζ≈0.997（欠）"},
        {100.0, 20.0, 1.0, "临界 ζ=1"},
        {100.0, 40.0, 1.0, "过阻尼 ζ=2"},
        {225.0, 9.0, 4.0, "欠阻尼 ζ=0.3（非单位质量）"},
    };
    for (const Case& c : cases) {
        const double omega0 = std::sqrt(c.stiffness / c.mass);
        const double zeta = c.damping / (2.0 * std::sqrt(c.stiffness * c.mass));
        const double settle = 5.0 / (std::max(zeta, 0.05) * omega0);
        Spring sp{c.stiffness, c.damping, c.mass};
        for (int i = 1; i < 64; ++i) {
            const double t = i / 64.0;
            const double ref = 1.0 - spring_y_ref(omega0, zeta, t * settle);
            CHECK_MESSAGE(eval(sp, t) == doctest::Approx(ref).epsilon(1e-12), c.name);
        }
        // 端点口径：t=1 强制到站（解析解在 settle 时刻 y≈e^{-5}，不到 0）。
        CHECK(eval(sp, 1.0) == 1.0);
        CHECK(eval(sp, 0.0) == 0.0);
    }
    // ζ 穿过 1 的连续性：临界两侧 0.999/1.001 与临界支在同一点的差有界。
    const double omega0 = 10.0;
    const double y_lo = spring_y_ref(omega0, 0.999, 0.3);
    const double y_mid = spring_y_ref(omega0, 1.0, 0.3);
    const double y_hi = spring_y_ref(omega0, 1.001, 0.3);
    CHECK(std::abs(y_lo - y_mid) < 0.01);
    CHECK(std::abs(y_hi - y_mid) < 0.01);
}

TEST_CASE("math/bezier: CubicBezier 与独立二分参考一致；恒等曲线走直线") {
    const CubicBezier identity{0.0, 0.0, 1.0, 1.0};
    const CubicBezier css_ease{0.25, 0.1, 0.25, 1.0};
    const CubicBezier standard{0.42, 0.0, 1.0, 1.0};
    for (int i = 0; i <= 40; ++i) {
        const double t = i / 40.0;
        CHECK(eval(identity, t) == doctest::Approx(t).epsilon(1e-12));
        CHECK(eval(css_ease, t) ==
              doctest::Approx(bezier_ref(0.25, 0.1, 0.25, 1.0, t)).epsilon(1e-9));
        CHECK(eval(standard, t) ==
              doctest::Approx(bezier_ref(0.42, 0.0, 1.0, 1.0, t)).epsilon(1e-9));
    }
    CHECK(eval(css_ease, 0.0) == 0.0);
    CHECK(eval(css_ease, 1.0) == 1.0);
}

TEST_CASE("math/bezier: Steps 三档 jump 与 Keyframe / Power / Damped / Ramp / Table") {
    const Steps end4{4, StepJump::End};
    CHECK(eval(end4, 0.0) == 0.0);
    CHECK(eval(end4, 0.24) == doctest::Approx(0.0));
    CHECK(eval(end4, 0.25) == doctest::Approx(0.25));
    CHECK(eval(end4, 0.99) == doctest::Approx(0.75));
    CHECK(eval(end4, 1.0) == 1.0);
    const Steps none4{4, StepJump::None};
    CHECK(eval(none4, 0.25) == doctest::Approx(0.0));
    CHECK(eval(none4, 0.5) == doctest::Approx(1.0 / 3.0));
    CHECK(eval(none4, 1.0) == 1.0);
    const Steps both4{4, StepJump::Both};
    CHECK(eval(both4, 0.0) == doctest::Approx(0.2));
    CHECK(eval(both4, 0.25) == doctest::Approx(0.4));
    CHECK(eval(both4, 1.0) == 1.0);

    const Keyframe kf{{{0.0, 0.0}, {0.5, 1.0}, {1.0, 0.0}}};
    CHECK(eval(kf, 0.25) == doctest::Approx(0.5));
    CHECK(eval(kf, 0.75) == doctest::Approx(0.5));
    CHECK(eval(kf, -1.0) == doctest::Approx(0.0));
    CHECK(eval(kf, 2.0) == doctest::Approx(0.0));

    const Power p3{3.0};
    CHECK(eval(p3, 0.5) == doctest::Approx(0.125));
    const Power p0{0.0};
    CHECK(eval(p0, 0.5) == doctest::Approx(1.0));
    const Power p25{2.5};
    CHECK(eval(p25, 0.5) == doctest::Approx(std::pow(0.5, 2.5)));

    const Damped d{};
    CHECK(eval(d, 0.0) == doctest::Approx(0.0));
    CHECK(eval(d, 0.13) > 0.0);  // 有输出（包络内振荡）

    const Ramp r{0.2, 0.2};
    CHECK(eval(r, 0.1) == 0.0);
    CHECK(eval(r, 0.5) == doctest::Approx(0.3 / 0.6));  // (0.5−0.2)/(1−0.4)
    CHECK(eval(r, 0.9) == 1.0);
    const Ramp full{0.6, 0.6};
    CHECK(eval(full, 0.5) == 0.0);  // 驻留覆盖全区间：无行进段

    const double table[] = {0.0, 0.5, 1.0};
    const TableEasing tb{table};
    CHECK(eval(tb, 0.25) == doctest::Approx(0.25));
    CHECK(eval(tb, 0.75) == doctest::Approx(0.75));
    CHECK(eval(tb, -1.0) == doctest::Approx(0.0));
    CHECK(eval(tb, 2.0) == doctest::Approx(1.0));
}

TEST_CASE("animation/dispatch: apply_easing 恒 ∈ [0,1]，九类分支全覆盖") {
    using termchart::animation::apply_easing;
    using termchart::animation::EasingFn;
    const double table[] = {0.0, 2.0, -1.0, 0.5};  // 故意越界的采样表
    const std::vector<EasingFn> fns = {
        Easing::EaseOutCubic,
        CubicBezier{0.25, 0.1, 0.25, 1.0},
        Steps{4, StepJump::End},
        Spring{},
        Keyframe{{{0.0, 0.0}, {1.0, 1.0}}},
        Power{2.0},
        Damped{},
        Ramp{0.1, 0.1},
        TableEasing{table},
    };
    for (const EasingFn& fn : fns) {
        for (int i = 0; i <= 100; ++i) {
            const double v = apply_easing(fn, i / 100.0);
            const bool in_range = v >= 0.0 && v <= 1.0;
            CHECK_MESSAGE(in_range, "apply_easing out of range");
        }
        CHECK(apply_easing(fn, -0.5) == 0.0);
    }
    // Damped（振荡尾巴）与 TableEasing（采样表）是"非过渡型"参数化：
    // 契约只有恒 ∈ [0,1]，没有 t ≥ 1 → 1 的端点语义（其余七类都有）。
    CHECK(apply_easing(EasingFn{Damped{}}, 1.5) == 0.0);   // 包络已衰减近零
    CHECK(apply_easing(EasingFn{TableEasing{table}}, 1.5) ==
          doctest::Approx(0.5));  // 采样表末值
    for (const EasingFn& fn :
         std::vector<EasingFn>{Easing::EaseOutCubic, CubicBezier{0.25, 0.1, 0.25, 1.0},
                               Steps{4, StepJump::End}, Spring{},
                               Keyframe{{{0.0, 0.0}, {1.0, 1.0}}}, Power{2.0},
                               Ramp{0.1, 0.1}}) {
        CHECK(apply_easing(fn, 1.5) == 1.0);
    }
    // Easing → EasingFn 隐式构造（接口点 2 的兼容口径）。
    const EasingFn implicit_ctor = Easing::EaseInOutQuad;
    CHECK(apply_easing(implicit_ctor, 0.5) == doctest::Approx(0.5));
}
