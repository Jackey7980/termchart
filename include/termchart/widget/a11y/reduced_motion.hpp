// @concept C-12
// reduced_motion.hpp.hpp —— 减少动效
// 手工填实：标记是否要求减少动效。
#ifndef TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP
#define TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::widget::a11y {

// 减少动效模式。
class ReducedMotion {
public:
    // 设置是否启用。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否启用。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::kit::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP
