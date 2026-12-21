// @concept C-01 C-11
// table_filter_builder.hpp —— table_filter_builder（行为层：Table 真实状态/测量/绘制/键位）
#ifndef TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP
#define TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP

#include <cstdint>
#include <string_view>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::data {

// table_filter_builder：角色 Grid，行为模式 Table。build/measure/键位均由真实算法驱动。
class TableFilterBuilderComponent final {
public:
    explicit TableFilterBuilderComponent(::termchart::NodeHandle handle)
        : behavior_(handle, "table_filter_builder", ::termchart::widget::Role::Grid, 1, 1) { behavior_.set_label_source(::termchart::widget::LabelSource::ChildrenText); }

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        behavior_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return behavior_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return behavior_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "table_filter_builder"; }

    [[nodiscard]] ::termchart::widget::KeyAction on_key(const ::termchart::interaction::KeyEvent& e) noexcept {
        return behavior_.on_key(e);
    }
    [[nodiscard]] std::uint32_t state_version() const noexcept { return behavior_.state_version(); }
    // 内容设定（真值写入行为层）。
    void set_text(std::string_view t) { behavior_.set_text(t); }
    void set_value(double v) noexcept { behavior_.set_value(v); }
    void set_selected(std::size_t i) noexcept { behavior_.set_selected(i); }

    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'A';
        contract.containment = "measure,hit,paint";
        contract.role = ::termchart::widget::Role::Grid;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        return contract;
    }
    void reset_transient() noexcept { behavior_.reset_transient(); }

private:
    ::termchart::widget::TableBehavior behavior_;
};

}  // namespace termchart::kit::widget::data

#endif  // TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP
