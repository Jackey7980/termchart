// @concept C-10 C-11
// inline_code.hpp —— inline_code（行为层：Container 真实状态/测量/绘制/键位）
#ifndef TERMCHART_WIDGET_TEXT_INLINE_CODE_HPP
#define TERMCHART_WIDGET_TEXT_INLINE_CODE_HPP

#include <cstdint>
#include <string_view>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::text {

// inline_code：角色 Generic，行为模式 Container。build/measure/键位均由真实算法驱动。
class InlineCodeComponent final {
public:
    explicit InlineCodeComponent(::termchart::NodeHandle handle)
        : behavior_(handle, "inline_code", ::termchart::widget::Role::Generic, 1) { behavior_.set_label_source(::termchart::widget::LabelSource::Text); }

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        behavior_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return behavior_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return behavior_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "inline_code"; }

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
        contract.tier = 'B';
        contract.containment = "measure,hit,paint";
        contract.role = ::termchart::widget::Role::Generic;
        contract.label_source = ::termchart::widget::LabelSource::Text;
        contract.has_measure = true;
        contract.has_hit = true;
        return contract;
    }
    void reset_transient() noexcept { behavior_.reset_transient(); }

private:
    ::termchart::widget::ContainerBehavior behavior_;
};

}  // namespace termchart::kit::widget::text

#endif  // TERMCHART_WIDGET_TEXT_INLINE_CODE_HPP
