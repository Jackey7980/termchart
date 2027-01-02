// @concept C-12 —— 本文件落地：焦点陷阱（记录陷阱范围的首尾 id）
// focus_trap.hpp —— 焦点陷阱
//   调用：FocusTrap::set()/first()/last()/contains()（设置陷阱范围）；首个 id。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_FOCUS_TRAP_HPP
#define TERMCHART_WIDGET_A11Y_FOCUS_TRAP_HPP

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

// 焦点陷阱：首尾焦点 id。
class FocusTrap {
public:
    // 设置陷阱范围。
    void set(std::uint64_t first, std::uint64_t last) noexcept { first_ = first; last_ = last; }
    // 首个 id。
    std::uint64_t first() const noexcept { return first_; }
    // 末个 id。
    std::uint64_t last() const noexcept { return last_; }
    // id 是否在范围内。
    bool contains(std::uint64_t id) const noexcept { return id >= first_ && id <= last_; }
private:
    std::uint64_t first_ = 0, last_ = 0;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_FOCUS_TRAP_HPP
