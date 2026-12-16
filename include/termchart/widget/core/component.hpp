// @concept C-11 C-12
// component.hpp —— 统一组件壳：登记名 + 契约卡 + desc 驱动（S11.1，header-only）
//
// 296 个组件共用这一个壳，不各自写状态机：壳持有句柄与契约卡，build 只消费
// arranger 给好的 box；算法一律委托 layout/core 与 scene IR。组件作者只实现 describe()。
#ifndef TERMCHART_WIDGET_CORE_COMPONENT_HPP
#define TERMCHART_WIDGET_CORE_COMPONENT_HPP

#include <cassert>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/composite_widget.hpp"
#include "termchart/widget/element.hpp"
#include "termchart/widget/node_desc.hpp"

namespace termchart::widget::core {

// 组件壳：继承深度固定 1（Element → Component），业务组件只能组合不能继承。
class Component final : public Element {
public:
    Component(termchart::NodeHandle handle, std::string_view registered_name,
              WidgetContract contract, std::span<const NodeDesc> desc) noexcept
        : handle_(handle), name_(registered_name), contract_(contract), desc_(desc) {}

    void build(const BuildContext& ctx, Node& out) override {
        // 壳本身是容器：每条 NodeDesc 转成一个子节点；desc 驱动统一走 build_node，
        // 组件作者不自己解释描述树。
        out.children.clear();
        out.children.reserve(desc_.size());
        for (const NodeDesc& item : desc_) {
            out.children.emplace_back();
            termchart::widget::build_node(item, ctx, out.children.back());
        }
        out.role = contract_.role;
        out.label_source = contract_.label_source;
    }

    [[nodiscard]] termchart::layout::core::Size measure(
        const termchart::layout::core::Constraints& c) const override {
        assert(contract_.tier != 'C' && "叶子组件必须自己实现 measure，不许走壳默认");
        return {c.min_w, c.min_h};
    }

    void reset_transient() noexcept override {
        // hover / pressed / focus-visual 是瞬态，必须可复位以支撑回放测试。
        transient_ = 0;
    }

    [[nodiscard]] termchart::NodeHandle handle() const noexcept { return handle_; }
    [[nodiscard]] std::string_view registered_name() const noexcept { return name_; }
    [[nodiscard]] const WidgetContract& contract() const noexcept { return contract_; }
    [[nodiscard]] std::uint8_t transient() const noexcept { return transient_; }
    void set_transient(std::uint8_t bits) noexcept { transient_ = bits; }

private:
    termchart::NodeHandle handle_;
    std::string_view name_;
    WidgetContract contract_;
    std::span<const NodeDesc> desc_;
    std::uint8_t transient_ = 0;
};

// 登记名必须是静态字符串字面量：运行期拼出来的名字进不了 catalog。
template <std::size_t N>
[[nodiscard]] constexpr bool valid_registered_name(const char (&name)[N]) noexcept {
    return N > 1 && name[0] != '\0';
}

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_COMPONENT_HPP
