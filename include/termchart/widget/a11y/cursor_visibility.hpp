// @concept C-12
// cursor_visibility.hpp.hpp —— 光标可见性
// 手工填实：保存光标是否可见。
#ifndef TERMCHART_WIDGET_A11Y_CURSOR_VISIBILITY_HPP
#define TERMCHART_WIDGET_A11Y_CURSOR_VISIBILITY_HPP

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

// 光标可见性。
class CursorVisibility {
public:
    // 设置可见性。
    void set(bool visible) noexcept { visible_ = visible; }
    // 是否可见。
    bool visible() const noexcept { return visible_; }
private:
    bool visible_ = true;
};

}  // namespace termchart::kit::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_CURSOR_VISIBILITY_HPP
