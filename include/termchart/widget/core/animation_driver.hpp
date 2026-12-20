// @concept C-01
// animation_driver.hpp.hpp —— 动画驱动
// 手工填实：按进度推进动画值。
#ifndef TERMCHART_WIDGET_CORE_ANIMATION_DRIVER_HPP
#define TERMCHART_WIDGET_CORE_ANIMATION_DRIVER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::widget::core {

// 动画驱动：线性插值进度。
class AnimationDriver {
public:
    // 用起止值构造。
    AnimationDriver(double from, double to) : from_(from), to_(to) {}
    // 计算进度 t 处的值（t 钳制到 0..1）。
    double value(double t) const noexcept {
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        return from_ + (to_ - from_) * t;
    }
private:
    double from_;
    double to_;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_ANIMATION_DRIVER_HPP
