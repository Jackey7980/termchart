// @concept C-01 —— 本文件落地：可见性观察（记录组件可见性）
// visibility_observer.hpp —— 可见性观察
//   调用：VisibilityObserver::set()/visible()（设置可见性）；是否可见。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::core {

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

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_VISIBILITY_OBSERVER_HPP
