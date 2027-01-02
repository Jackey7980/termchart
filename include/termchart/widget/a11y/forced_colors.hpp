// @concept C-12 —— 本文件落地：强制颜色（标记系统是否接管配色）
// forced_colors.hpp.hpp —— 强制颜色
// 本文件：标记系统是否接管配色。
#ifndef TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP
#define TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::a11y {

// 强制颜色模式。
class ForcedColors {
public:
    // 设置是否启用。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否启用。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP
