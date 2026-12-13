// composite_widget.cpp —— NodeDesc 的唯一驱动器
#include "termchart/widget/composite_widget.hpp"

#include <algorithm>

namespace termchart::widget {

CompositeWidget::CompositeWidget(NodeHandle handle, std::span<const NodeDesc> desc,
                                 WidgetContract contract) noexcept
    : handle_(handle), desc_(desc), contract_(contract) {}

void build_node(const NodeDesc& desc, const BuildContext& ctx, Node& out) {
    out.content = is_content(desc.type) ? ContentKind::Text : ContentKind::Children;
    out.role = desc.a11y.role;
    out.label_source = desc.a11y.label_source;
    out.state = ctx.inherited_state;
    if (has_flag(desc, kFlagEnabled) == false) {
        out.state |= kStateDisabled;
    }
    if (desc.type == NodeType::Overlay) {
        out.content = ContentKind::Children;
    }
    // 结构指纹即内容版本：形状不变就不重建子树，只改内容（1.12.7 复用判据）。
    out.content_version = static_cast<std::uint32_t>(fingerprint(desc));
    out.children.clear();
    out.children.reserve(desc.children.size());
    for (const NodeDesc& child : desc.children) {
        out.children.emplace_back();
        build_node(child, ctx, out.children.back());
    }
}

void CompositeWidget::build(const BuildContext& ctx, Node& out) {
    if (desc_.empty()) {
        return;
    }
    // 传播规则：disabled / focus-within 向下；hover / pressed 只命中节点自己。
    BuildContext child_ctx = ctx;
    child_ctx.inherited_state |= (transient_state_ & (kStateDisabled | kStateFocusWithin));
    build_node(desc_.front(), child_ctx, out);
}

termchart::layout::core::Size CompositeWidget::measure(
    const termchart::layout::core::Constraints& c) const {
    if (desc_.empty()) {
        return termchart::layout::core::Size{c.min_w, c.min_h};
    }
    const NodeDesc& d = desc_.front();
    return termchart::layout::core::Size{c.clamp_w(d.width.preferred),
                                         c.clamp_h(d.height.preferred)};
}

Element* CompositeWidget::hit(termchart::Point local) noexcept {
    if (desc_.empty() || !has_flag(desc_.front(), kFlagPointerEvents)) {
        return nullptr;  // 装饰层不吃命中（1.15.4）
    }
    (void)local;  // 精确命中由 arrange 产生的 box 判定，这里只守 pointer-events 位
    return this;
}

void CompositeWidget::reset_transient() noexcept {
    transient_state_ = 0;
}

bool CompositeWidget::validate() const noexcept {
    return !desc_.empty() && valid_tree(desc_.front(), true) && valid_contract(contract_);
}

}  // namespace termchart::widget
