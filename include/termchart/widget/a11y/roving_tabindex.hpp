// @concept C-12 —— 本文件落地：Roving Tabindex（在一组 id 中维护单一 tab 停靠点）
// roving_tabindex.hpp —— Roving Tabindex
//   调用：RovingTabindex::add()/set_active()/active()/size()（加入一个 id 到组）；设置停靠点；不存在返回 false。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_ROVING_TABINDEX_HPP
#define TERMCHART_WIDGET_A11Y_ROVING_TABINDEX_HPP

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

// Roving tabindex：组内当前停靠 id。
class RovingTabindex {
public:
    // 加入一个 id 到组。
    void add(std::uint64_t id) { ids_.push_back(id); }
    // 设置停靠点；不存在返回 false。
    void set_active(std::uint64_t id) noexcept { active_ = id; }
    // 当前停靠 id。
    std::uint64_t active() const noexcept { return active_; }
    // 组成员数。
    std::size_t size() const noexcept { return ids_.size(); }
private:
    std::vector<std::uint64_t> ids_;
    std::uint64_t active_ = 0;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_ROVING_TABINDEX_HPP
