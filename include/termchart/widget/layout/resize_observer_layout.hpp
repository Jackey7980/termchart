// @concept C-09
// resize_observer_layout.hpp —— S11.2 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_GEN_S11_2_RESIZE_OBSERVER_LAYOUT_HPP
#define TERMCHART_GEN_S11_2_RESIZE_OBSERVER_LAYOUT_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::gen_widget::gen_layout {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class ResizeObserverLayoutComponent final {
public:
    explicit ResizeObserverLayoutComponent(::termchart::NodeHandle handle)
        : shell_(handle, "resize_observer_layout", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "resize_observer_layout"; }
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
        static const ::termchart::widget::NodeDesc kDesc[1] = { ::termchart::widget::NodeDesc() };
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    termchart::widget::core::Component shell_;
};

}  // namespace termchart::gen_widget::gen_layout

#endif  // TERMCHART_GEN_S11_2_RESIZE_OBSERVER_LAYOUT_HPP
