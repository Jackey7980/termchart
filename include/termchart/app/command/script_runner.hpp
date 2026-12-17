// @concept C-07
// script_runner.hpp —— S12.2 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_GEN_S12_2_SCRIPT_RUNNER_HPP
#define TERMCHART_GEN_S12_2_SCRIPT_RUNNER_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::gen_app::gen_command {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class ScriptRunnerComponent final {
public:
    explicit ScriptRunnerComponent(::termchart::NodeHandle handle)
        : shell_(handle, "script_runner", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "script_runner"; }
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

}  // namespace termchart::gen_app::gen_command

#endif  // TERMCHART_GEN_S12_2_SCRIPT_RUNNER_HPP
