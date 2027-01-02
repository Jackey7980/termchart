// @concept C-02 C-09 C-11
// behavior/container.hpp —— 布局容器：hbox / vbox / grid / dock
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_CONTAINER_HPP
#define TERMCHART_WIDGET_BEHAVIOR_CONTAINER_HPP

#include <algorithm>
#include <utility>
#include <vector>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

布局容器：hbox / vbox / grid / dock -------------------------
// 容器不再画 1×1 点阵：它遍历孩子的真实尺寸，按布局模式聚合得到自身尺寸，
// 并把每个孩子摆到真实 box 上。孩子尺寸由 child_sizes_ 提供（measure 的结果）。
class ContainerBehavior final : public Behavior {
public:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    enum class Layout : std::uint8_t { HBox, VBox, Grid, Dock };

    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    ContainerBehavior(NodeHandle h, std::string_view n, Role role, std::size_t children = 1)
        : Behavior(h, n, BehaviorKind::Container, role) { set_count(children); }

    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void set_layout(Layout l) noexcept { layout_ = l; }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    [[nodiscard]] Layout layout() const noexcept { return layout_; }
    void set_gap(int cells) noexcept { gap_ = std::max(0, cells); }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void set_child_size(std::size_t i, int w, int h) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (child_sizes_.size() <= i) child_sizes_.resize(i + 1);
        child_sizes_[i] = {w, h};
    }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    [[nodiscard]] std::pair<int, int> child_size(std::size_t i) const noexcept {
        return i < child_sizes_.size() ? child_sizes_[i] : std::pair<int, int>{1, 1};
    }

    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const std::uint8_t st = node_state();
        int x = 0, y = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < count(); ++i) {
            const auto [w, h] = child_size(i);
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (w <= 0 || h <= 0) continue;
            int cx = x, cy = y;
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            switch (layout_) {
                case Layout::HBox: x += w + gap_; break;
                case Layout::VBox: y += h + gap_; break;
                case Layout::Grid: {
                    const int cols = std::max(1, grid_cols_);
                    cx = (static_cast<int>(i) % cols) * (max_child_w() + gap_);
                    cy = (static_cast<int>(i) / cols) * (max_child_h() + gap_);
                    break;
                }
                case Layout::Dock: cx = 0; cy = 0; break;  // 停靠边：全部贴左上角叠放
            }
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            AddContent(out, ContentKind::Fill, {}, cx, cy, w, h, st);
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    Size measure_content(const Constraints&) const noexcept override {
        int w = 0, h = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        switch (layout_) {
            case Layout::HBox:
                w = static_cast<int>(count()) > 0 ? -gap_ : 0;
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                for (std::size_t i = 0; i < count(); ++i) {
                    const auto [cw, ch] = child_size(i);
                    w += cw + gap_;
                    h = std::max(h, ch);
                }
                break;
            case Layout::VBox:
                h = static_cast<int>(count()) > 0 ? -gap_ : 0;
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                for (std::size_t i = 0; i < count(); ++i) {
                    const auto [cw, ch] = child_size(i);
                    h += ch + gap_;
                    w = std::max(w, cw);
                }
                break;
            case Layout::Grid: {
                const int cols = std::max(1, grid_cols_);
                const int rows = (static_cast<int>(count()) + cols - 1) / cols;
                w = cols * (max_child_w() + gap_) - gap_;
                h = rows * (max_child_h() + gap_) - gap_;
                break;
            }
            case Layout::Dock:
                w = max_child_w();
                h = max_child_h();
                break;
        }
        return Size{CellLength::cell(std::max(0, w)), CellLength::cell(std::max(0, h))};
    }
private:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    int max_child_w() const noexcept {
        int m = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < count(); ++i) m = std::max(m, child_size(i).first);
        return m;
    }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    int max_child_h() const noexcept {
        int m = 0;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < count(); ++i) m = std::max(m, child_size(i).second);
        return m;
    }
    Layout layout_ = Layout::HBox;
    int gap_ = 0;
    int grid_cols_ = 2;
    std::vector<std::pair<int, int>> child_sizes_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIORS_HPP

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_CONTAINER_HPP
