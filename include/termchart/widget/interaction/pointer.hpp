// @concept C-03 C-12
// pointer —— pointer.hpp —— 指针三段式、a11y 树、浮层五层制与 inert/retargeting（规格 1.13.6–1.15.4，header-only）
// pointer.hpp —— 指针三段式、a11y 树、浮层五层制与 inert/retargeting（规格 1.13.6–1.15.4，header-only）
#ifndef TERMCHART_WIDGET_INTERACTION_POINTER_HPP
#define TERMCHART_WIDGET_INTERACTION_POINTER_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/element.hpp"
#include "termchart/widget/role.hpp"

namespace termchart::widget::pointer_flow {

using termchart::NodeHandle;

// S9.4 三段式：捕获全员经过、目标 Handled 即停、冒泡 Stop 才停。
enum class RoutePhase : std::uint8_t { Capture, Target, Bubble };
enum class RouteResult : std::uint8_t { Ignored, Handled, Stop };

using RouteHandler = std::function<RouteResult(NodeHandle, RoutePhase)>;

[[nodiscard]] inline bool dispatch_pointer(std::span<const NodeHandle> path,
                                           const RouteHandler& handler) noexcept {
    if (path.empty()) return false;
    for (NodeHandle h : path) {
        (void)handler(h, RoutePhase::Capture);  // 谁也不许停
    }
    if (handler(path.back(), RoutePhase::Target) == RouteResult::Handled) {
        return true;
    }
    for (auto it = path.rbegin() + 1; it != path.rend(); ++it) {
        if (handler(*it, RoutePhase::Bubble) == RouteResult::Stop) {
            break;
        }
    }
    return true;
}

// S9.11 装饰不吃命中：PointerEvents::None 的节点在命中表构建时就被剔除。
enum class PointerEvents : std::uint8_t { Auto, None };

// S9.12 inert 是"封死"而不是"拦住"：焦点、命中、a11y 三处同时消失。
enum class InertBit : std::uint8_t {
    Focus = 1u << 0,
    Hit = 1u << 1,
    A11y = 1u << 2,
};
[[nodiscard]] constexpr bool is_inert(std::uint8_t mask, InertBit bit) noexcept {
    return (mask & static_cast<std::uint8_t>(bit)) != 0;
}
inline constexpr std::uint8_t kInertAll = static_cast<std::uint8_t>(InertBit::Focus) |
                                          static_cast<std::uint8_t>(InertBit::Hit) |
                                          static_cast<std::uint8_t>(InertBit::A11y);

// S9.13 retargeting：跨 scope 的事件对外伪装成宿主（portal 内的点击看起来来自 portal 宿主）。
[[nodiscard]] inline NodeHandle retarget(NodeHandle origin, NodeHandle host,
                                         NodeHandle scope_root) noexcept {
    if (origin && scope_root && origin.index >= scope_root.index) {
        return host ? host : scope_root;
    }
    return origin;
}

// S9.7 a11y 语义树：role + label + live region，与视觉表现分叉但同构。
struct A11yNode {
    NodeHandle handle{};
    Role role = Role::None;
    LabelSource label_source = LabelSource::None;
    std::string_view label;
    std::uint8_t state = 0;
    bool live_polite = false;
    bool hidden = false;
    std::vector<A11yNode> children;
};

[[nodiscard]] inline std::string_view aria_role(Role role) noexcept {
    switch (role) {
        case Role::Button: return "button";
        case Role::Checkbox: return "checkbox";
        case Role::List: return "list";
        case Role::Tab: return "tab";
        case Role::Tree: return "tree";
        default: return "generic";
    }
}

[[nodiscard]] inline bool accessible(const A11yNode& node) noexcept {
    return !node.hidden && node.role != Role::None;
}

// 从组件 IR 构建语义树：build 阶段只产 Node，a11y 树在这里单独导出（跨端只比它）。
[[nodiscard]] inline A11yNode build_a11y_tree(const termchart::widget::Node& node,
                                              NodeHandle handle) noexcept {
    A11yNode out;
    out.handle = handle;
    out.role = node.role;
    out.label_source = node.label_source;
    out.label = node.text;
    out.state = node.state;
    out.hidden = node.role == Role::None;
    out.children.reserve(node.children.size());
    for (std::size_t i = 0; i < node.children.size(); ++i) {
        out.children.push_back(build_a11y_tree(node.children[i],
                                               NodeHandle{static_cast<std::uint32_t>(i + 1), 1}));
    }
    return out;
}

// 装饰节点（PointerEvents::None）从命中路径里剔除，走不到三段式。
[[nodiscard]] inline std::vector<NodeHandle> filter_pointer_events(
    std::span<const NodeHandle> path, std::span<const PointerEvents> events) noexcept {
    std::vector<NodeHandle> out;
    out.reserve(path.size());
    for (std::size_t i = 0; i < path.size() && i < events.size(); ++i) {
        if (events[i] == PointerEvents::Auto) {
            out.push_back(path[i]);
        }
    }
    return out;
}

// S9.9 浮层五层制：层序固定，不靠调用方传 z-index。
enum class OverlayLayer : std::uint8_t {
    Content = 0,
    Interactive = 1,
    Floating = 2,
    Modal = 3,
    Diagnostic = 4,
};
[[nodiscard]] constexpr std::uint8_t overlay_rank(OverlayLayer layer) noexcept {
    return static_cast<std::uint8_t>(layer);
}

// S9.10 滚动链 overscroll 默认 contain（故意与 Web 相反）：不向上冒泡滚动。
enum class OverscrollPolicy : std::uint8_t { Contain, ChainToParent };
[[nodiscard]] constexpr OverscrollPolicy default_overscroll() noexcept {
    return OverscrollPolicy::Contain;
}
[[nodiscard]] inline bool should_chain_scroll(OverscrollPolicy policy, bool at_edge) noexcept {
    return at_edge && policy == OverscrollPolicy::ChainToParent;
}

}  // namespace termchart::widget::pointer_flow

#endif  // TERMCHART_WIDGET_INTERACTION_POINTER_HPP
