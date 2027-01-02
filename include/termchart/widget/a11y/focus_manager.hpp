// @concept C-12 —— 本文件落地：焦点管理（按 id 记录当前焦点）
// focus_manager.hpp —— 焦点管理
//   调用：FocusManager::focus()/clear()/focused()/has_focus()（设置焦点）；清除焦点。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_FOCUS_MANAGER_HPP
#define TERMCHART_WIDGET_A11Y_FOCUS_MANAGER_HPP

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

// 焦点管理：当前焦点 id（0 表示无）。
class FocusManager {
public:
    // 设置焦点。
    void focus(std::uint64_t id) noexcept { focused_ = id; }
    // 清除焦点。
    void clear() noexcept { focused_ = 0; }
    // 当前焦点 id。
    std::uint64_t focused() const noexcept { return focused_; }
    // 是否有焦点。
    bool has_focus() const noexcept { return focused_ != 0; }
private:
    std::uint64_t focused_ = 0;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_FOCUS_MANAGER_HPP
