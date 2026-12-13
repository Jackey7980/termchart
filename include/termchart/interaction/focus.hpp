// focus.hpp —— 焦点管理（在给定的可聚焦顺序上前后移动）
//
// S0 改动：焦点身份从 `uint32_t` 改为 64 位代际句柄 `core::NodeHandle`。
// 理由是焦点链**跨帧持有身份**——32 位槽位在虚拟化列表里每秒被复用数百次，
// 焦点会"悄悄跳到另一个节点上"。句柄带代际，槽回收后旧句柄自然失配。
//
// 本文件仍不遍历控件树：谁来给顺序由调用方决定（widget 层收 `TabStop` 后
// 用 widget/focus_order.hpp 排序，再交给这里）。
#ifndef TERMCHART_INTERACTION_FOCUS_HPP
#define TERMCHART_INTERACTION_FOCUS_HPP

#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/export.hpp"

namespace termchart::interaction {

class FocusChain {
public:
    // kNullNode 表示"无焦点"。空句柄与"槽 0"同一编码，所以槽 0 不分配。
    TERMCHART_API void set(NodeHandle id) noexcept;
    [[nodiscard]] TERMCHART_API NodeHandle current() const noexcept;
    [[nodiscard]] TERMCHART_API bool is_focused(NodeHandle id) const noexcept;
    TERMCHART_API void clear() noexcept;
    // 该句柄是否仍被持有（槽被回收后返回 false，用于"焦点已消失"的清理）。
    [[nodiscard]] TERMCHART_API bool empty() const noexcept;

    // 在 order 内移动；当前不在 order 中时落到首/末项。order 为空则不变。
    TERMCHART_API void next(const std::vector<NodeHandle>& order) noexcept;
    TERMCHART_API void prev(const std::vector<NodeHandle>& order) noexcept;

private:
    NodeHandle current_{};
};

}  // namespace termchart::interaction

#endif  // TERMCHART_INTERACTION_FOCUS_HPP
