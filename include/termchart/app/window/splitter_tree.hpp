// @concept C-03 C-12
// splitter_tree.hpp —— S12.4 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S12_4_SPLITTER_TREE_HPP
#define TERMCHART_KIT_S12_4_SPLITTER_TREE_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::app::window {

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class SplitterTreeComponent final {
public:
    explicit SplitterTreeComponent(::termchart::NodeHandle handle)
        : shell_(handle, "splitter_tree", default_contract(), descriptions()) {}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "splitter_tree"; }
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
            d.key = "splitter_tree_child";
            return d;
        }()};
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Column;
            d.key = "splitter_tree";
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

}  // namespace termchart::kit::app::window

#endif  // TERMCHART_KIT_S12_4_SPLITTER_TREE_HPP
