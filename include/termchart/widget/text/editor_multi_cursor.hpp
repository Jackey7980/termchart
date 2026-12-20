// @concept C-10 C-11
// editor_multi_cursor.hpp —— 多光标编辑
// 手工填实：真实组件，产出唯一语义的 Node IR。
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <cstdint>
#include <span>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::kit::widget::text {

// 多光标编辑：Column 节点，2 个语义孩子，角色 Generic。
class EditorMultiCursorComponent final {
public:
    // 用节点句柄构造。
    explicit EditorMultiCursorComponent(::termchart::NodeHandle handle)
        : shell_(handle, "editor_multi_cursor", default_contract(), descriptions()) {}

    // 构建 Node IR。
    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {
        shell_.build(ctx, out);
    }
    // 测量尺寸。
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {
        return shell_.measure(c);
    }
    // 节点句柄。
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept { return shell_.handle(); }
    // 稳定注册名。
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "editor_multi_cursor"; }
    // 唯一契约卡。
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'A';
        contract.containment = "layout,paint";
        contract.role = ::termchart::widget::Role::Generic;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        return contract;
    }
    // 复位瞬态。
    void reset_transient() noexcept { shell_.reset_transient(); }

private:
    // 语义描述树：由人工语义表决定结构。
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {
        static const ::termchart::widget::NodeDesc leaf[2] = {
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "editor_multi_cursor_child_0";
                return d;
            }(),
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "editor_multi_cursor_child_1";
                return d;
            }()
        };
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Column;
            d.key = "editor_multi_cursor";
            d.flags = ::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | ::termchart::widget::kFlagPointerEvents | ::termchart::widget::kFlagFocusable;
            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);
            d.a11y.role = ::termchart::widget::Role::Generic;
            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;
            return d;
        }()};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    ::termchart::widget::core::Component shell_;
};

}  // namespace termchart::kit::widget::text

#endif  // TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP
