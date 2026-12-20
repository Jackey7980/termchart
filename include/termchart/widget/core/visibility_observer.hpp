// @concept C-01
// visibility_observer.hpp.hpp —— 可见性观察
// 手工填实：记录组件可见性。
#ifndef TERMCHART_WIDGET_CORE_VISIBILITY_OBSERVER_HPP
#define TERMCHART_WIDGET_CORE_VISIBILITY_OBSERVER_HPP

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

// 可见性观察：是否可见。
class VisibilityObserver {
public:
    // 设置可见性。
    void set(bool visible) noexcept { visible_ = visible; }
    // 是否可见。
    bool visible() const noexcept { return visible_; }
private:
    bool visible_ = true;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_VISIBILITY_OBSERVER_HPP
