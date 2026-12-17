// @concept C-11
// table_filter_builder.hpp —— S11.11 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_GEN_S11_11_TABLE_FILTER_BUILDER_HPP
#define TERMCHART_GEN_S11_11_TABLE_FILTER_BUILDER_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::gen_widget::gen_media {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class TableFilterBuilderComponent final {
public:
    explicit TableFilterBuilderComponent(::termchart::NodeHandle handle)
        : shell_(handle, descriptions(), default_contract()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "table_filter_builder"; }
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'C';
        contract.containment = "size";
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
    termchart::widget::CompositeWidget shell_;
};

}  // namespace termchart::gen_widget::gen_media

#endif  // TERMCHART_GEN_S11_11_TABLE_FILTER_BUILDER_HPP
