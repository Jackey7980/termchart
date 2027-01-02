// @concept C-02 C-09 C-11
// behavior/discrete.hpp —— 离散选择：tabs / radio / segmented
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_DISCRETE_HPP
#define TERMCHART_WIDGET_BEHAVIOR_DISCRETE_HPP

#include <string>
#include <utility>
#include <vector>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 离散选择：tabs / radio / segmented -------------------------
/// P0 迁入的真身（§17.34.2 第 1 步），语义见文件头。
class DiscreteBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    DiscreteBehavior(NodeHandle h, std::string_view n, Role role,
                     std::vector<std::string> items = {})
        : Behavior(h, n, BehaviorKind::Discrete, role), items_(std::move(items)) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        set_count(items_.size());
    }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void set_item(std::size_t i, std::string t) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (i >= items_.size()) items_.resize(i + 1);
        items_[i] = std::move(t);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        set_count(items_.size());
    }

    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        int x = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < items_.size(); ++i) {
            const bool on = i == selected_;
            std::uint8_t st = on ? (node_state() | kStateSelected) : node_state();
            const int w = std::max(1, static_cast<int>(text_width(items_[i]).floor_units()) + 2);
            Node& tab = AddContent(out, ContentKind::Text, items_[i], x, 0, w, 1, st);
            tab.role = Role::Tab;
            x += w;
        }
        out.content_version = state_version();
        (void)ctx;
    }

protected:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    Size measure_content(const Constraints&) const noexcept override {
        int w = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (const auto& s : items_) w += std::max(1, static_cast<int>(text_width(s).floor_units()) + 2);
        return Size{CellLength::cell(w), CellLength::cell(1)};
    }
private:
    std::vector<std::string> items_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_DISCRETE_HPP
