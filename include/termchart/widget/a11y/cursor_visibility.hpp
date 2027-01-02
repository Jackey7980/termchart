// @concept C-12 —— 本文件落地：光标可见性（保存光标是否可见）
// cursor_visibility.hpp —— 光标可见性
//   调用：CursorVisibility::set()/visible()（设置可见性）；是否可见。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::a11y {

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

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_CURSOR_VISIBILITY_HPP
