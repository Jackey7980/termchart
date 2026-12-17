// @concept C-07
// lifecycle_hooks.hpp —— S12.1 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_GEN_S12_1_LIFECYCLE_HOOKS_HPP
#define TERMCHART_GEN_S12_1_LIFECYCLE_HOOKS_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::gen_app::gen_runtime {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class LifecycleHooksComponent final {
public:
    explicit LifecycleHooksComponent(::termchart::NodeHandle handle)
        : shell_(handle, "lifecycle_hooks", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "lifecycle_hooks"; }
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

}  // namespace termchart::gen_app::gen_runtime

#endif  // TERMCHART_GEN_S12_1_LIFECYCLE_HOOKS_HPP
