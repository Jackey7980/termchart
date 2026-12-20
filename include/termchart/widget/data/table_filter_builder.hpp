// @concept C-01 C-11
// table_filter_builder.hpp —— table_filter_builder 数据展示
// 手工填实：真实组件，产出唯一语义的 Node IR。
#ifndef TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP
#define TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP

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

namespace termchart::kit::widget::data {

// table_filter_builder 数据展示：Grid 节点，3 个语义孩子，角色 Grid。
class TableFilterBuilderComponent final {
public:
    // 用节点句柄构造。
    explicit TableFilterBuilderComponent(::termchart::NodeHandle handle)
        : shell_(handle, "table_filter_builder", default_contract(), descriptions()) {}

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
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "table_filter_builder"; }
    // 唯一契约卡。
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {
        ::termchart::widget::WidgetContract contract;
        contract.tier = 'A';
        contract.containment = "layout,paint";
        contract.role = ::termchart::widget::Role::Grid;
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        return contract;
    }
    // 复位瞬态。
    void reset_transient() noexcept { shell_.reset_transient(); }

private:
    // 语义描述树：由人工语义表决定结构。
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {
        static const ::termchart::widget::NodeDesc leaf[3] = {
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "table_filter_builder_child_0";
                return d;
            }(),
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "table_filter_builder_child_1";
                return d;
            }(),
            [] {
                ::termchart::widget::NodeDesc d;
                d.type = ::termchart::widget::NodeType::Text;
                d.key = "table_filter_builder_child_2";
                return d;
            }()
        };
        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {
            ::termchart::widget::NodeDesc d;
            d.type = ::termchart::widget::NodeType::Grid;
            d.key = "table_filter_builder";
            d.flags = ::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | ::termchart::widget::kFlagPointerEvents;
            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);
            d.a11y.role = ::termchart::widget::Role::Grid;
            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;
            return d;
        }()};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }
    ::termchart::widget::core::Component shell_;
};

}  // namespace termchart::kit::widget::data

#endif  // TERMCHART_WIDGET_DATA_TABLE_FILTER_BUILDER_HPP
