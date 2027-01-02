// @concept C-02 C-09 C-11
// behavior/tree.hpp —— 层级展开：tree_view / menu
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_TREE_HPP
#define TERMCHART_WIDGET_BEHAVIOR_TREE_HPP

#include <string>
#include <utility>
#include <vector>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 层级展开：tree_view / menu ---------------------------------
/// P0 迁入的真身（§17.34.2 第 1 步），语义见文件头。
class TreeBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    TreeBehavior(NodeHandle h, std::string_view n, Role role, std::size_t rows = 1)
        : Behavior(h, n, BehaviorKind::Tree, role) { set_count(rows); }
    // 设置第 i 行的文本与缩进层级（0=根，1=子，2=孙...）。
    void set_row(std::size_t i, std::string t, std::size_t depth = 0) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (rows_text_.size() <= i) { rows_text_.resize(i + 1); depths_.resize(i + 1); }
        rows_text_[i] = std::move(t);
        depths_[i] = depth;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        set_count(rows_text_.size());
    }
    /// 单独改第 i 行缩进层级（0=根）。
    void set_depth(std::size_t i, std::size_t depth) noexcept {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (i < depths_.size()) depths_[i] = depth;
    }
    /// 读第 i 行层级。
    [[nodiscard]] std::size_t depth(std::size_t i) const noexcept {
        return i < depths_.size() ? depths_[i] : 0;
    }
    /// 展开/收起切换。
    void toggle(std::size_t row) noexcept { set_expanded(row, !expanded(row)); }

    // 某行是否可见：沿深度回退找最近一层祖先，若该祖先未展开则本行被折叠隐藏。
    [[nodiscard]] bool visible(std::size_t i) const noexcept {
        const std::size_t d = depth(i);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t j = i; j-- > 0;) {
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (depth(j) < d && !expanded(j)) return false;
        }
        return true;
    }

    /// 只产可见行（折叠祖先的后代不进 IR）；每层缩进 2 格。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        int y = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < rows_text_.size(); ++i) {
            if (!visible(i)) continue;  // 折叠的祖先：后代不进入显示 IR
            std::uint8_t st = node_state();
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (i == selected_) st |= kStateFocusWithin;
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (expanded(i)) st |= kStateExpanded;
            const int indent = static_cast<int>(depth(i)) * 2;  // 每层缩进 2 格
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            AddContent(out, ContentKind::Text, rows_text_[i], indent, y,
                       std::max(1, static_cast<int>(text_width(rows_text_[i]).floor_units())), 1, st);
            ++y;
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    /// 宽 = 可见行最宽（含缩进），高 = 可见行数。
    Size measure_content(const Constraints&) const noexcept override {
        std::int32_t w = 0;
        std::size_t visible_rows = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < rows_text_.size(); ++i) {
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (!visible(i)) continue;
            ++visible_rows;
            w = std::max(w, text_width(rows_text_[i]).floor_units() +
                            static_cast<std::int32_t>(depth(i)) * 2);
        }
        return Size{CellLength::cell(std::max<std::int32_t>(1, w)), CellLength::cell(static_cast<int>(visible_rows))};
    }
private:
    std::vector<std::string> rows_text_;
    std::vector<std::size_t> depths_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_TREE_HPP
