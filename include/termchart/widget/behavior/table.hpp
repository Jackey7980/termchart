// @concept C-02 C-09 C-11
// behavior/table.hpp —— 二维滚动：data_table / grid
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_TABLE_HPP
#define TERMCHART_WIDGET_BEHAVIOR_TABLE_HPP

#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 二维滚动：data_table / grid --------------------------------
// 真实表格：表头行 + 列分隔线 + 四边框 + 可见数据行。可见行数由视口约束决定
// （set_viewport 或 Constraints::max_h），不再写死 24。
class TableBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    TableBehavior(NodeHandle h, std::string_view n, Role role,
                  std::size_t rows = 1, std::size_t cols = 1)
        : Behavior(h, n, BehaviorKind::Table, role) { set_extent(rows, cols); }

    /// 写一格（越界自动扩表）。
    void set_cell(std::size_t r, std::size_t c, std::string v) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (cells_.size() <= r) cells_.resize(r + 1);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (cells_[r].size() <= c) cells_[r].resize(c + 1);
        cells_[r][c] = std::move(v);
    }
    /// 写表头列（有表头时 build 加表头行与分隔线）。
    void set_header(std::size_t c, std::string v) {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (header_.size() <= c) header_.resize(c + 1);
        header_[c] = std::move(v);
    }
    void set_col_width(int cells) noexcept { col_width_ = CellLength::cell(std::max(1, cells)); }
    // 视口高度（数据行数）：0 表示跟随约束 max_h，未设上限时显示全部 rows_。
    void set_viewport(std::size_t rows) noexcept { viewport_ = rows; }

    /// 可见数据行数 = min(rows_, viewport_, max_h)。
    [[nodiscard]] std::size_t visible_rows(const Constraints& c) const noexcept {
        std::size_t cap = rows_;
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (viewport_) cap = std::min(cap, viewport_);
        const int maxh = c.max_h.floor_units();
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (maxh > 0) cap = std::min(cap, static_cast<std::size_t>(maxh));
        return cap;
    }

    /// 上下框 + 表头行 + 分隔线 + 数据行 + 列线（全部真实 Line/Text 节点）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const std::uint8_t st = node_state();
        const int cw = col_width_.floor_units();
        const int total_w = static_cast<int>(cols_) * cw + static_cast<int>(cols_) + 1;  // 含列线

        // 上边框（Line）。
        AddContent(out, ContentKind::Line, {}, 0, 0, total_w, 1, st);
        int y = 1;
        // 表头行（Text）。
        if (!header_.empty()) {
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            for (std::size_t c = 0; c < cols_; ++c) {
                const std::string_view hv = c < header_.size() ? std::string_view(header_[c]) : std::string_view{};
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                AddContent(out, ContentKind::Text, hv, static_cast<int>(c) * (cw + 1) + 1, y, cw, 1,
                           st | kStateFocusWithin);
            }
            // 表头与数据分隔线（Line）。
            AddContent(out, ContentKind::Line, {}, 0, y + 1, total_w, 1, st);
            y += 2;
        }
        // 数据行 + 列分隔线（Line）。
        const std::size_t data_rows = visible_rows(ctx.constraints);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        for (std::size_t r = 0; r < data_rows; ++r) {
            const std::size_t row = scroll_top_ + r;
            const std::uint8_t rst = (row == selected_) ? (st | kStateSelected) : st;
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            for (std::size_t c = 0; c < cols_; ++c) {
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                AddContent(out, ContentKind::Text, cell(row, c), static_cast<int>(c) * (cw + 1) + 1,
                           y, cw, 1, rst);
            }
            /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
            for (std::size_t c = 0; c <= cols_; ++c) {
                /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
                AddContent(out, ContentKind::Line, {}, static_cast<int>(c) * (cw + 1), y, 1, 1, st);
            }
            ++y;
        }
        // 下边框（Line）。
        AddContent(out, ContentKind::Line, {}, 0, y, total_w, 1, st);
        out.content_version = state_version();
    }
protected:
    /// 宽 = 列数×列宽+列线；高 = 可见行 + 表头 2 行 + 上下框。
    Size measure_content(const Constraints& c) const noexcept override {
        const int cw = col_width_.floor_units();
        const int total_w = static_cast<int>(cols_) * cw + static_cast<int>(cols_) + 1;
        const int total_h = static_cast<int>(visible_rows(c)) + (header_.empty() ? 0 : 2) + 2;
        return Size{CellLength::cell(total_w), CellLength::cell(total_h)};
    }
private:
    /// 读格（越界返回空视图，不抛）。
    std::string_view cell(std::size_t r, std::size_t c) const {
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (r < cells_.size() && c < cells_[r].size()) return cells_[r][c];
        return {};
    }
    std::vector<std::vector<std::string>> cells_;
    std::vector<std::string> header_;
    CellLength col_width_ = CellLength::cell(8);
    std::size_t viewport_ = 0;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_TABLE_HPP
