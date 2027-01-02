// animation/easing_dispatch.cpp —— apply_easing 的 variant 分发（见头文件）
//
// 组合层纪律（§4.2 / R16）：这里只允许"取分支 → 调 math::eval → 钳位"，
// 不得出现任何公式实现；超越函数调用一律来自 math/。
#include "termchart/animation/easing_dispatch.hpp"

namespace termchart::animation {
namespace {

double clamp01(double v) noexcept {
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

}  // namespace

double apply_easing(const EasingFn& fn, double t) noexcept {
    // 非有限 t：与 math::ease 口径一致，视为界外 → 0。
    if (!(t == t) || t - t != 0.0) {  // NaN 或 ±Inf（不引 <cmath> 的轻量判定）
        return 0.0;
    }
    return clamp01(std::visit(
        [t](const auto& curve) { return math::eval(curve, t); }, fn));
}

}  // namespace termchart::animation
