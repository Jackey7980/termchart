// @concept C-03 C-12
// overlay_router.hpp —— overlay_router 组件
// 手工填实：真实组件，产出唯一语义的 Node IR。
#ifndef TERMCHART_WIDGET_OVERLAY_OVERLAY_ROUTER_HPP
#define TERMCHART_WIDGET_OVERLAY_OVERLAY_ROUTER_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <cstdint>
#include <span>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::overlay {

// overlay_router 组件：Column 节点，2 个语义孩子，角色 Group。
class OverlayRouterComponent final {
public:
    // 用节点句柄构造。
    explicit OverlayRouterComponent(::termchart::NodeHandle handle)
        : shell_(handle, "overlay_router", default_contract(), descriptions()) {}

    // 构建 Node IR。
    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    // 测量尺寸。
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    // 节点句柄。
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    // 稳定注册名。
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "overlay_router"; }
    // 唯一契约卡。
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'A';
        contract.containment = "layout,paint";
        contract.role = ::termchart::widget::Role::Group;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        return contract;
    }
    // 复位瞬态。
    void reset_transient() noexcept { shell_.reset_transient(); }

private:
    // 语义描述树：由人工语义表决定结构。
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {
        static const ::termchart::widget::NodeDesc leaf[2] = {
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "overlay_router_child_0";
                return d;
            }(),
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "overlay_router_child_1";
                return d;
            }()
        };
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Column;
            d.key = "overlay_router";
            d.flags = ::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | ::termchart::widget::kFlagPointerEvents;
            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);
            d.a11y.role = ::termchart::widget::Role::Group;
            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;
            return d;
        }()};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    ::termchart::widget::core::Component shell_;
};

}  // namespace termchart::kit::widget::overlay

#endif  // TERMCHART_WIDGET_OVERLAY_OVERLAY_ROUTER_HPP
