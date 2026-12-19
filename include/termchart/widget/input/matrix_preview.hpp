// @concept C-03 C-07
// matrix_preview.hpp —— S11.13 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S11_13_MATRIX_PREVIEW_HPP
#define TERMCHART_KIT_S11_13_MATRIX_PREVIEW_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::input {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class MatrixPreviewComponent final {
public:
    explicit MatrixPreviewComponent(::termchart::NodeHandle handle)
        : shell_(handle, "matrix_preview", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "matrix_preview"; }
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'B';
        contract.containment = "measure,hit,paint";
        contract.role = ::termchart::widget::Role::TextBox;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        contract.has_measure = true;
        contract.has_hit = true;
        return contract;
    }
    void reset_transient() noexcept { shell_.reset_transient(); }

private:
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {
        static const ::termchart::widget::NodeDesc leaf[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Text;
            d.key = "matrix_preview_child";
            return d;
        }()};
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Grid;
            d.key = "matrix_preview";
            d.flags = ::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | ::termchart::widget::kFlagPointerEvents | ::termchart::widget::kFlagFocusable;
            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);
            d.a11y.role = ::termchart::widget::Role::TextBox;
            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;
            return d;
        }()};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    termchart::widget::core::Component shell_;
};

}  // namespace termchart::kit::widget::input

#endif  // TERMCHART_KIT_S11_13_MATRIX_PREVIEW_HPP
