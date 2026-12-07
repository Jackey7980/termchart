// math/scalar/easing.cpp —— 缓动曲线实现（自 app/animation.cpp 下沉，行为逐字不变）
#include "termchart/math/scalar/easing.hpp"

#include <cmath>

namespace termchart::math {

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
        case Easing::EaseInQuad:
            return x * x;
        case Easing::EaseOutQuad:
            return 1.0 - (1.0 - x) * (1.0 - x);
        case Easing::EaseInOutQuad:
            return x < 0.5 ? 2.0 * x * x : 1.0 - 2.0 * (1.0 - x) * (1.0 - x);
        case Easing::EaseInCubic:
            return x * x * x;
        case Easing::EaseOutCubic:
            return 1.0 - (1.0 - x) * (1.0 - x) * (1.0 - x);
        case Easing::EaseInOutCubic:
            return x < 0.5 ? 4.0 * x * x * x
                           : 1.0 - 4.0 * (1.0 - x) * (1.0 - x) * (1.0 - x);
    }
    return x;
}

}  // namespace termchart::math
