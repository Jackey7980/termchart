// @concept C-02 C-09 C-11
// behavior/push.hpp —— 简单按钮：button / checkbox / toggle
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_PUSH_HPP
#define TERMCHART_WIDGET_BEHAVIOR_PUSH_HPP

#include <string>
#include <utility>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 简单按钮：button / checkbox / toggle ------------------------
/// P0 迁入的真身（§17.34.2 第 1 步），语义见文件头。
class PushBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    PushBehavior(NodeHandle h, std::string_view n, Role role, std::string label = {})
        : Behavior(h, n, BehaviorKind::Push, role), label_(std::move(label)) {}
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const int w = std::max(1, static_cast<int>(text_width(label_).floor_units()) + 2);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        AddContent(out, ContentKind::Text, label_, 0, 0, w, 1, node_state());
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(std::max(1, static_cast<int>(text_width(label_).floor_units()) + 2)),
                    CellLength::cell(1)};
    }
private:
    std::string label_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_PUSH_HPP
