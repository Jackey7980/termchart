// @concept C-11 C-12
// composite_widget.hpp —— 唯一驱动 NodeDesc 的类（规格 1.22.8 / 3.0.11，继承深度 1）
//
// 手写类由 check_widget_contract 静态检查；本类由 valid_tree + valid_contract 在运行期
// （编译期常量 desc 可 static_assert）校验。两条路共用同一张契约卡，不许各自演化。
#ifndef TERMCHART_WIDGET_COMPOSITE_WIDGET_HPP
#define TERMCHART_WIDGET_COMPOSITE_WIDGET_HPP

#include <cstdint>
#include <span>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/element.hpp"

namespace termchart::widget {

class CompositeWidget final : public Element {
public:
    CompositeWidget(NodeHandle handle, std::span<const NodeDesc> desc,
                    WidgetContract contract) noexcept;

    void build(const BuildContext& ctx, Node& out) override;
    [[nodiscard]] termchart::layout::core::Size measure(
        const termchart::layout::core::Constraints& c) const override;
    [[nodiscard]] Element* hit(termchart::Point local) noexcept override;
    void reset_transient() noexcept override;

    [[nodiscard]] bool validate() const noexcept;
    [[nodiscard]] const NodeDesc& desc() const noexcept { return desc_.front(); }
    [[nodiscard]] const WidgetContract& contract() const noexcept { return contract_; }
    [[nodiscard]] NodeHandle handle() const noexcept { return handle_; }
    [[nodiscard]] std::uint8_t transient_state() const noexcept { return transient_state_; }

private:
    NodeHandle handle_;
    std::span<const NodeDesc> desc_;
    WidgetContract contract_;
    std::uint8_t transient_state_ = 0;  // 可快照、可复位，禁止隐藏可变成员影响渲染
};

// 描述树 → Node 的纯转换：build 只消费 arrange 给好的 box，不产出布局结果。
void build_node(const NodeDesc& desc, const BuildContext& ctx, Node& out);

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_COMPOSITE_WIDGET_HPP
