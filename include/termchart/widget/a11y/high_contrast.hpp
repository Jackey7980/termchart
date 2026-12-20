// @concept C-12
// high_contrast.hpp.hpp —— 高对比度
// 手工填实：标记高对比度模式。
#ifndef TERMCHART_WIDGET_A11Y_HIGH_CONTRAST_HPP
#define TERMCHART_WIDGET_A11Y_HIGH_CONTRAST_HPP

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

// 高对比度模式。
class HighContrast {
public:
    // 设置是否启用。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否启用。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::kit::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_HIGH_CONTRAST_HPP
