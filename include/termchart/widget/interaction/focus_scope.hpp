// @concept C-03 —— 本文件落地：Tab 顺序、scope 栈、roving、IME 边界与虚拟焦点（规格 1.13.1–1.13.10，header-only）
// focus_scope.hpp —— Tab 顺序、scope 栈、roving、IME 边界与虚拟焦点（规格 1.13.1–1.13.10，header-only）
//
// Tab 顺序必须由树生成（S0 已提供 collect_tab_stops / order_tab_stops），调用方拼不出来；
// IME composition 期间绝不允许 propose —— 那会把未提交的拼音写进真值。
#ifndef TERMCHART_WIDGET_INTERACTION_FOCUS_SCOPE_HPP
#define TERMCHART_WIDGET_INTERACTION_FOCUS_SCOPE_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/focus_visual.hpp"
#include "termchart/widget/focus_order.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget::focus_flow {

using termchart::NodeHandle;

// S9.1 Tab 顺序由树生成：收集 + 排序两段式（S0），这里只做入口与去重。
[[nodiscard]] inline std::vector<NodeHandle> tab_order_from_tree(Widget& root) {
    // S0 把收集与排序分成两段：这里必须显式排序，否则 tabindex 不生效。
    const std::vector<TabStop> stops = order_tab_stops(root.tab_stops());
    // 同一句柄在一帧内只允许出现一次：重复会让 Tab 在两处之间来回跳。
    std::vector<NodeHandle> unique;
    for (const TabStop& stop : stops) {
        if (std::find(unique.begin(), unique.end(), stop.handle) == unique.end()) {
            unique.push_back(stop.handle);
        }
    }
    return unique;
}

// S9.2 scope 栈四件事：嵌套、暂停、恢复、跳过。暂停中的 scope 不参与 Tab。
class FocusScopeStack {
public:
    void push(NodeHandle scope) noexcept { scopes_.push_back(scope); }
    void pop() noexcept { if (!scopes_.empty()) scopes_.pop_back(); }
    [[nodiscard]] NodeHandle current() const noexcept {
        return scopes_.empty() ? NodeHandle{} : scopes_.back();
    }
    void pause(NodeHandle scope) noexcept {
        if (std::find(paused_.begin(), paused_.end(), scope) == paused_.end()) {
            paused_.push_back(scope);
        }
    }
    void resume(NodeHandle scope) noexcept {
        paused_.erase(std::remove(paused_.begin(), paused_.end(), scope), paused_.end());
    }
    [[nodiscard]] bool is_paused(NodeHandle scope) const noexcept {
        return std::find(paused_.begin(), paused_.end(), scope) != paused_.end();
    }
    [[nodiscard]] std::size_t depth() const noexcept { return scopes_.size(); }

private:
    std::vector<NodeHandle> scopes_;
    std::vector<NodeHandle> paused_;
};

// S9.3 roving tab stop：组内只有一个 tab stop，方向键在组内移动它。
class RovingTabStop {
public:
    void set_members(std::vector<NodeHandle> members) noexcept { members_ = std::move(members); }
    [[nodiscard]] NodeHandle current() const noexcept {
        return members_.empty() ? NodeHandle{} : members_[index_];
    }
    void set_current(NodeHandle h) noexcept {
        const auto it = std::find(members_.begin(), members_.end(), h);
        if (it != members_.end()) {
            index_ = static_cast<std::size_t>(it - members_.begin());
        }
    }
    [[nodiscard]] NodeHandle next() noexcept {
        if (members_.empty()) return NodeHandle{};
        index_ = (index_ + 1) % members_.size();
        return members_[index_];
    }
    [[nodiscard]] NodeHandle previous() noexcept {
        if (members_.empty()) return NodeHandle{};
        index_ = (index_ + members_.size() - 1) % members_.size();
        return members_[index_];
    }

private:
    std::vector<NodeHandle> members_;
    std::size_t index_ = 0;
};

// S9.5 IME 提交边界：composition 期间不许 propose（写进真值就是拼音泄漏）。
class ImeGuard {
public:
    void begin() noexcept { composing_ = true; }
    void commit() noexcept { composing_ = false; ++commits_; }
    void cancel() noexcept { composing_ = false; }
    [[nodiscard]] bool can_propose() const noexcept { return !composing_; }
    [[nodiscard]] bool composing() const noexcept { return composing_; }
    [[nodiscard]] std::uint32_t commits() const noexcept { return commits_; }

private:
    bool composing_ = false;
    std::uint32_t commits_ = 0;
};

// S9.6 焦点自动滚入视口：只算新 scroll，不改槽（offset 仍归 owner）。
[[nodiscard]] inline std::int64_t scroll_into_view(std::int64_t scroll_top,
                                                  std::int32_t viewport_h,
                                                  std::int64_t focus_top,
                                                  std::int64_t focus_bottom) noexcept {
    if (focus_top < scroll_top) return focus_top;
    if (focus_bottom > scroll_top + viewport_h) return focus_bottom - viewport_h;
    return scroll_top;  // 已在视口内，不动，避免抖动
}

// S9.8 ActiveDescendant：虚拟化时焦点落在"虚拟行"上，真 DOM 焦点仍在容器。
struct ActiveDescendant {
    NodeHandle container{};
    NodeHandle virtual_focus{};
    [[nodiscard]] bool valid() const noexcept {
        return container && virtual_focus && container != virtual_focus;
    }
};

// S9.14 focus-visible：结构态与视觉态正交（S0 已分开），这里只提供判定入口。
[[nodiscard]] constexpr FocusVisual focus_visual_for(bool keyboard_initiated,
                                                    bool programmatic) noexcept {
    if (programmatic) return FocusVisual::Programmatic;
    return keyboard_initiated ? FocusVisual::Visible : FocusVisual::None;
}

}  // namespace termchart::widget::focus_flow

#endif  // TERMCHART_WIDGET_INTERACTION_FOCUS_SCOPE_HPP
