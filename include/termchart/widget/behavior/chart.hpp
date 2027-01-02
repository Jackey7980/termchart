// @concept C-02 C-09 C-11
// behavior/chart.hpp —— 图表：chart / sparkline（数据 → 轴/刻度/标签/柱）
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_CHART_HPP
#define TERMCHART_WIDGET_BEHAVIOR_CHART_HPP

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 图表：chart / sparkline（数据 → 轴/刻度/标签/柱）------------
// 真实柱状图：Y 轴(Line) + X 轴(Line) + 上下刻度标签(Text) + 按可用宽度均分的
// 柱(Fill)。绘图高度由 set_height 或约束 max_h 决定，柱宽 = 数据区宽度 / 点数。
class ChartBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    ChartBehavior(NodeHandle h, std::string_view n, Role role, std::vector<double> data = {})
        : Behavior(h, n, BehaviorKind::Glyph, role), data_(std::move(data)) {}

    void set_height(int rows) noexcept { height_ = std::max(3, rows); }
    void set_width(int cols) noexcept { width_ = std::max(2, cols); }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    [[nodiscard]] int plot_height(const Constraints& c) const noexcept {
        const int maxh = c.max_h.floor_units();
        return maxh > 0 ? std::max(3, std::min(height_, maxh)) : height_;
    }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    [[nodiscard]] int plot_width(const Constraints& c) const noexcept {
        const int maxw = c.max_w.floor_units();
        return maxw > 0 ? std::max(2, std::min(width_, maxw)) : width_;
    }

    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        out.content_version = state_version();
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (data_.empty()) return;

        const std::uint8_t st = node_state();
        const int H = plot_height(ctx.constraints);
        const int W = plot_width(ctx.constraints);
        const int axis_x = 0;         // Y 轴在第 0 列
        const int base_y = H - 2;     // X 轴在倒数第二行，末行为刻度标签
        const int plot_w = W - 1;     // 除去 Y 轴后的绘图宽度
        const double hi = *std::max_element(data_.begin(), data_.end());
        const double lo = *std::min_element(data_.begin(), data_.end());
        const double span = hi - lo;

        // Y 轴（Line）+ X 轴（Line）。
        AddContent(out, ContentKind::Line, {}, axis_x, 0, 1, base_y + 1, st);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        AddContent(out, ContentKind::Line, {}, axis_x, base_y, W, 1, st);
        // Y 轴上下刻度标签（Text）。
        AddContent(out, ContentKind::Text, fmt(hi), axis_x + 1, 0,
                   std::max(1, static_cast<int>(fmt(hi).size())), 1, st);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (span > 0) {
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            AddContent(out, ContentKind::Text, fmt(lo), axis_x + 1, base_y - 1,
                       std::max(1, static_cast<int>(fmt(lo).size())), 1, st);
        }
        // 柱：按绘图区宽度均分，柱宽至少 1 格，柱高按 (v-lo)/span 缩放。
        const std::size_t n = data_.size();
        const int bar_w = std::max(1, plot_w / static_cast<int>(n));
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t i = 0; i < n; ++i) {
            const int bx = axis_x + 1 + static_cast<int>(i) * bar_w;
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            if (bx >= W) break;
            const int bw = std::min(bar_w, W - bx);
            const int bar_h = scale_to_cells(data_[i], lo, hi, base_y - 1);
            const int h = std::max(1, std::min(bar_h, base_y - 1));
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            AddContent(out, ContentKind::Fill, {}, bx, base_y - h, bw, h, st);
            // X 轴刻度标签（首点与末点，避免拥挤）。
            if (i == 0 || i == n - 1) {
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                AddContent(out, ContentKind::Text, std::to_string(i + 1), bx, base_y + 1,
                           std::min(bw, 4), 1, st);
            }
        }
    }
protected:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    Size measure_content(const Constraints& c) const noexcept override {
        return Size{CellLength::cell(plot_width(c)), CellLength::cell(plot_height(c))};
    }
private:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    static std::string fmt(double v) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", v);
        return std::string(buf);
    }
    int height_ = 8;  // 默认高度，可配置/受约束收缩
    int width_ = 24;  // 默认宽度，可配置/受约束收缩
    std::vector<double> data_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_CHART_HPP
