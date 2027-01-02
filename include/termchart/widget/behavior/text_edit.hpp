// @concept C-02 C-09 C-11
// behavior/text_edit.hpp —— 文本编辑：text_input / text_area
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_TEXT_EDIT_HPP
#define TERMCHART_WIDGET_BEHAVIOR_TEXT_EDIT_HPP

#include <string>
#include <utility>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 文本编辑：text_input / text_area ----------------------------
/// P0 迁入的真身（§17.34.2 第 1 步），语义见文件头。
class TextEditBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    TextEditBehavior(NodeHandle h, std::string_view n, Role role, std::string initial = {})
        : Behavior(h, n, BehaviorKind::TextEdit, role) { set_text(initial); set_cursor(initial.size()); }

    /// 文本 + 光标 Fill 节点（真实位置，非装饰占位）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        AddContent(out, ContentKind::Text, text(), 0, 0,
                   std::max(1, static_cast<int>(text_width(text()).floor_units())), 1, node_state());
        // 光标：在 cursor 处的一个 Fill 节点（真实位置，不是装饰占位）。
        const auto prefix = text().substr(0, cursor());
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        AddContent(out, ContentKind::Fill, {}, static_cast<int>(text_width(prefix).floor_units()),
                   0, 1, 1, node_state() | kStateFocusWithin);
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    /// 宽 = 文本宽 + 光标 1 格。
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(std::max(1, static_cast<int>(text_width(text()).floor_units()) + 1)),
                    CellLength::cell(1)};
    }
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_TEXT_EDIT_HPP
