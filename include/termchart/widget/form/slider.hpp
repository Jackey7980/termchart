// @concept C-01 C-02 C-12
// slider.hpp —— 连续值滑块（行为层：状态 + 内容测量 + 轨道/游标绘制 + 键位）
#ifndef TERMCHART_WIDGET_FORM_SLIDER_HPP
#define TERMCHART_WIDGET_FORM_SLIDER_HPP

#include <cstdint>
#include <string_view>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::form {

// 滑块：value∈[min,max]，键位增减，measure 看轨道，build 画轨道+填充+游标。
class SliderComponent final {
public:
    explicit SliderComponent(::termchart::NodeHandle handle)
        : behavior_(handle, "slider", ::termchart::widget::Role::ProgressBar, 0, 100, 1) { behavior_.set_label_source(::termchart::widget::LabelSource::Value); }

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        behavior_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return behavior_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return behavior_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "slider"; }

    // 连续值状态与键位（真实迁移）。
    void set_value(double v) noexcept { behavior_.set_value(v); }
    [[nodiscard]] double value() const noexcept { return behavior_.value(); }
    void set_range(double lo, double hi, double step) noexcept { behavior_.set_range(lo, hi, step); }
    [[nodiscard]] ::termchart::widget::KeyAction on_key(const ::termchart::interaction::KeyEvent& e) noexcept {
        return behavior_.on_key(e);
    }
    [[nodiscard]] std::uint32_t state_version() const noexcept { return behavior_.state_version(); }

    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'B';
        contract.containment = "measure,hit,paint";
        contract.role = ::termchart::widget::Role::ProgressBar;
        contract.label_source = ::termchart::widget::LabelSource::Value;
        contract.has_measure = true;
        contract.has_hit = true;
        return contract;
    }
    void reset_transient() noexcept { behavior_.reset_transient(); }

private:
    ::termchart::widget::ContinuousBehavior behavior_;
};

}  // namespace termchart::kit::widget::form

#endif  // TERMCHART_WIDGET_FORM_SLIDER_HPP
