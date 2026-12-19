// @concept C-01 C-11
// workspace_tabs.hpp —— S11.10 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S11_10_WORKSPACE_TABS_HPP
#define TERMCHART_KIT_S11_10_WORKSPACE_TABS_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::data {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class WorkspaceTabsComponent final {
public:
    explicit WorkspaceTabsComponent(::termchart::NodeHandle handle)
        : shell_(handle, "workspace_tabs", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "workspace_tabs"; }
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'A';
        contract.containment = "layout,paint";
        contract.role = ::termchart::widget::Role::Generic;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        
        return contract;
    }
    void reset_transient() noexcept { shell_.reset_transient(); }

private:
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {
        static const ::termchart::widget::NodeDesc leaf[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Text;
            d.key = "workspace_tabs_child";
            return d;
        }()};
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Column;
            d.key = "workspace_tabs";
            d.flags = ::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | ::termchart::widget::kFlagPointerEvents;
            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);
            d.a11y.role = ::termchart::widget::Role::Generic;
            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;
            return d;
        }()};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    termchart::widget::core::Component shell_;
};

}  // namespace termchart::kit::widget::data

#endif  // TERMCHART_KIT_S11_10_WORKSPACE_TABS_HPP
