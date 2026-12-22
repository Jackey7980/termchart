// @concept C-02 C-09 C-11
// behaviors.hpp —— 八类真实行为实现（继承 Behavior，各自有 measure/build/键位算法）
//
// 每类都是真算法：measure 从内容算尺寸，build 产出带 Fill/Line/Text 与真实
// box/text/state 的 Node IR，不是 shell_.build 转发。绘制只产 IR，不动设备。
#ifndef TERMCHART_WIDGET_BEHAVIORS_HPP
#define TERMCHART_WIDGET_BEHAVIORS_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>

#include "termchart/widget/behavior.hpp"

namespace termchart::widget {

// 把一个 CellLength 写进 SubRect 的宽/高（1/64 定点 → 整数格，向下取整）。
inline void set_box_w(SubRect& b, CellLength w) noexcept { b.w = w.floor_units(); }
inline void set_box_h(SubRect& b, CellLength h) noexcept { b.h = h.floor_units(); }

// 追加一个内容节点：content/text/box/state 都是真值。
inline Node& AddContent(Node& parent, ContentKind kind, std::string_view text,
                        int x, int y, int w, int h, std::uint8_t state) {
    parent.children.emplace_back();
    Node& n = parent.children.back();
    n.content = kind;
    n.text = text;
    n.box = SubRect{x, y, w, h};
    n.state = state;
    n.content_version = static_cast<std::uint32_t>(parent.content_version + 1);
    return n;
}

// ---------- 1. 连续值：slider / progress / scrollbar ----------------------
class ContinuousBehavior final : public Behavior {
public:
    ContinuousBehavior(NodeHandle h, std::string_view n, Role role, double lo, double hi, double step)
        : Behavior(h, n, BehaviorKind::Continuous, role) { set_range(lo, hi, step); }

    // 轨道宽度（格）：默认 24，可配置；既用于 build 画轨道，也用于 measure。
    void set_track_cells(int cells) noexcept { track_cells_ = std::max(2, cells); }
    [[nodiscard]] int track_cells() const noexcept { return track_cells_; }

    // 实际轨道列数：受宽度约束收缩，但不小于 2 格（轨道 + 游标各至少 1 格）。
    [[nodiscard]] int effective_track(const Constraints& c) const noexcept {
        const int cap = c.max_w.floor_units();
        return std::max(2, std::min(track_cells_, cap));
    }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.text = {};
        out.children.clear();
        const std::uint8_t st = node_state();
        const double span = max_ - min_;
        const int track = effective_track(ctx.constraints);
        const int filled = span > 0 ? static_cast<int>(std::lround((value_ - min_) / span * track)) : 0;
        // 游标必须落在合法列 0..track-1；value==max 时落在最右一列而非轨道外。
        const int pos = std::clamp(filled, 0, track - 1);
        // 轨道（Fill）+ 已填充段（Fill）+ 游标（Glyph）
        AddContent(out, ContentKind::Fill, {}, 0, 0, track, 1, st);
        if (pos > 0) AddContent(out, ContentKind::Fill, {}, 0, 0, pos, 1, st);
        AddContent(out, ContentKind::Glyph, "\xe2\x94\x82", pos, 0, 1, 1, st);
        out.content_version = state_version();
    }

protected:
    Size measure_content(const Constraints& c) const noexcept override {
        return Size{CellLength::cell(effective_track(c)), CellLength::cell(1)};
    }
private:
    int track_cells_ = 24;
};

// ---------- 2. 离散选择：tabs / radio / segmented -------------------------
class DiscreteBehavior final : public Behavior {
public:
    DiscreteBehavior(NodeHandle h, std::string_view n, Role role, std::vector<std::string> items)
        : Behavior(h, n, BehaviorKind::Discrete, role), items_(std::move(items)) {
        set_count(items_.size());
    }
    void set_item(std::size_t i, std::string t) {
        if (i >= items_.size()) items_.resize(i + 1);
        items_[i] = std::move(t);
        set_count(items_.size());
    }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        int x = 0;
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
    Size measure_content(const Constraints&) const noexcept override {
        int w = 0;
        for (const auto& s : items_) w += std::max(1, static_cast<int>(text_width(s).floor_units()) + 2);
        return Size{CellLength::cell(w), CellLength::cell(1)};
    }
private:
    std::vector<std::string> items_;
};

// ---------- 3. 二维滚动：data_table / grid --------------------------------
// 真实表格：表头行 + 列分隔线 + 四边框 + 可见数据行。可见行数由视口约束决定
// （set_viewport 或 Constraints::max_h），不再写死 24。
class TableBehavior final : public Behavior {
public:
    TableBehavior(NodeHandle h, std::string_view n, Role role, std::size_t rows, std::size_t cols)
        : Behavior(h, n, BehaviorKind::Table, role) { set_extent(rows, cols); }

    void set_cell(std::size_t r, std::size_t c, std::string v) {
        if (cells_.size() <= r) cells_.resize(r + 1);
        if (cells_[r].size() <= c) cells_[r].resize(c + 1);
        cells_[r][c] = std::move(v);
    }
    void set_header(std::size_t c, std::string v) {
        if (header_.size() <= c) header_.resize(c + 1);
        header_[c] = std::move(v);
    }
    void set_col_width(int cells) noexcept { col_width_ = CellLength::cell(std::max(1, cells)); }
    // 视口高度（数据行数）：0 表示跟随约束 max_h，未设上限时显示全部 rows_。
    void set_viewport(std::size_t rows) noexcept { viewport_ = rows; }

    [[nodiscard]] std::size_t visible_rows(const Constraints& c) const noexcept {
        std::size_t cap = rows_;
        if (viewport_) cap = std::min(cap, viewport_);
        const int maxh = c.max_h.floor_units();
        if (maxh > 0) cap = std::min(cap, static_cast<std::size_t>(maxh));
        return cap;
    }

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
            for (std::size_t c = 0; c < cols_; ++c) {
                const std::string_view hv = c < header_.size() ? std::string_view(header_[c]) : std::string_view{};
                AddContent(out, ContentKind::Text, hv, static_cast<int>(c) * (cw + 1) + 1, y, cw, 1,
                           st | kStateFocusWithin);
            }
            // 表头与数据分隔线（Line）。
            AddContent(out, ContentKind::Line, {}, 0, y + 1, total_w, 1, st);
            y += 2;
        }
        // 数据行 + 列分隔线（Line）。
        const std::size_t data_rows = visible_rows(ctx.constraints);
        for (std::size_t r = 0; r < data_rows; ++r) {
            const std::size_t row = scroll_top_ + r;
            const std::uint8_t rst = (row == selected_) ? (st | kStateSelected) : st;
            for (std::size_t c = 0; c < cols_; ++c) {
                AddContent(out, ContentKind::Text, cell(row, c), static_cast<int>(c) * (cw + 1) + 1,
                           y, cw, 1, rst);
            }
            for (std::size_t c = 0; c <= cols_; ++c) {
                AddContent(out, ContentKind::Line, {}, static_cast<int>(c) * (cw + 1), y, 1, 1, st);
            }
            ++y;
        }
        // 下边框（Line）。
        AddContent(out, ContentKind::Line, {}, 0, y, total_w, 1, st);
        out.content_version = state_version();
    }
protected:
    Size measure_content(const Constraints& c) const noexcept override {
        const int cw = col_width_.floor_units();
        const int total_w = static_cast<int>(cols_) * cw + static_cast<int>(cols_) + 1;
        const int total_h = static_cast<int>(visible_rows(c)) + (header_.empty() ? 0 : 2) + 2;
        return Size{CellLength::cell(total_w), CellLength::cell(total_h)};
    }
private:
    std::string_view cell(std::size_t r, std::size_t c) const {
        if (r < cells_.size() && c < cells_[r].size()) return cells_[r][c];
        return {};
    }
    std::vector<std::vector<std::string>> cells_;
    std::vector<std::string> header_;
    CellLength col_width_ = CellLength::cell(8);
    std::size_t viewport_ = 0;
};

// ---------- 4. 层级展开：tree_view / menu ---------------------------------
class TreeBehavior final : public Behavior {
public:
    TreeBehavior(NodeHandle h, std::string_view n, Role role, std::size_t rows)
        : Behavior(h, n, BehaviorKind::Tree, role) { set_count(rows); }
    // 设置第 i 行的文本与缩进层级（0=根，1=子，2=孙...）。
    void set_row(std::size_t i, std::string t, std::size_t depth = 0) {
        if (rows_text_.size() <= i) { rows_text_.resize(i + 1); depths_.resize(i + 1); }
        rows_text_[i] = std::move(t);
        depths_[i] = depth;
        set_count(rows_text_.size());
    }
    void set_depth(std::size_t i, std::size_t depth) noexcept {
        if (i < depths_.size()) depths_[i] = depth;
    }
    [[nodiscard]] std::size_t depth(std::size_t i) const noexcept {
        return i < depths_.size() ? depths_[i] : 0;
    }
    void toggle(std::size_t row) noexcept { set_expanded(row, !expanded(row)); }

    // 某行是否可见：沿深度回退找最近一层祖先，若该祖先未展开则本行被折叠隐藏。
    [[nodiscard]] bool visible(std::size_t i) const noexcept {
        const std::size_t d = depth(i);
        for (std::size_t j = i; j-- > 0;) {
            if (depth(j) < d && !expanded(j)) return false;
        }
        return true;
    }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        int y = 0;
        for (std::size_t i = 0; i < rows_text_.size(); ++i) {
            if (!visible(i)) continue;  // 折叠的祖先：后代不进入显示 IR
            std::uint8_t st = node_state();
            if (i == selected_) st |= kStateFocusWithin;
            if (expanded(i)) st |= kStateExpanded;
            const int indent = static_cast<int>(depth(i)) * 2;  // 每层缩进 2 格
            AddContent(out, ContentKind::Text, rows_text_[i], indent, y,
                       std::max(1, static_cast<int>(text_width(rows_text_[i]).floor_units())), 1, st);
            ++y;
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        std::int32_t w = 0;
        std::size_t visible_rows = 0;
        for (std::size_t i = 0; i < rows_text_.size(); ++i) {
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

// ---------- 5. 文本编辑：text_input / text_area ----------------------------
class TextEditBehavior final : public Behavior {
public:
    TextEditBehavior(NodeHandle h, std::string_view n, Role role, std::string initial)
        : Behavior(h, n, BehaviorKind::TextEdit, role) { set_text(initial); set_cursor(initial.size()); }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        AddContent(out, ContentKind::Text, text(), 0, 0,
                   std::max(1, static_cast<int>(text_width(text()).floor_units())), 1, node_state());
        // 光标：在 cursor 处的一个 Fill 节点（真实位置，不是装饰占位）。
        const auto prefix = text().substr(0, cursor());
        AddContent(out, ContentKind::Fill, {}, static_cast<int>(text_width(prefix).floor_units()),
                   0, 1, 1, node_state() | kStateFocusWithin);
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(std::max(1, static_cast<int>(text_width(text()).floor_units()) + 1)),
                    CellLength::cell(1)};
    }
};

// ---------- 6. 图表：chart / sparkline（数据 → 轴/刻度/标签/柱）------------
// 真实柱状图：Y 轴(Line) + X 轴(Line) + 上下刻度标签(Text) + 按可用宽度均分的
// 柱(Fill)。绘图高度由 set_height 或约束 max_h 决定，柱宽 = 数据区宽度 / 点数。
class ChartBehavior final : public Behavior {
public:
    ChartBehavior(NodeHandle h, std::string_view n, Role role, std::vector<double> data)
        : Behavior(h, n, BehaviorKind::Glyph, role), data_(std::move(data)) {}

    void set_height(int rows) noexcept { height_ = std::max(3, rows); }
    void set_width(int cols) noexcept { width_ = std::max(2, cols); }
    [[nodiscard]] int plot_height(const Constraints& c) const noexcept {
        const int maxh = c.max_h.floor_units();
        return maxh > 0 ? std::max(3, std::min(height_, maxh)) : height_;
    }
    [[nodiscard]] int plot_width(const Constraints& c) const noexcept {
        const int maxw = c.max_w.floor_units();
        return maxw > 0 ? std::max(2, std::min(width_, maxw)) : width_;
    }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        out.content_version = state_version();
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
        AddContent(out, ContentKind::Line, {}, axis_x, base_y, W, 1, st);
        // Y 轴上下刻度标签（Text）。
        AddContent(out, ContentKind::Text, fmt(hi), axis_x + 1, 0,
                   std::max(1, static_cast<int>(fmt(hi).size())), 1, st);
        if (span > 0) {
            AddContent(out, ContentKind::Text, fmt(lo), axis_x + 1, base_y - 1,
                       std::max(1, static_cast<int>(fmt(lo).size())), 1, st);
        }
        // 柱：按绘图区宽度均分，柱宽至少 1 格，柱高按 (v-lo)/span 缩放。
        const std::size_t n = data_.size();
        const int bar_w = std::max(1, plot_w / static_cast<int>(n));
        for (std::size_t i = 0; i < n; ++i) {
            const int bx = axis_x + 1 + static_cast<int>(i) * bar_w;
            if (bx >= W) break;
            const int bw = std::min(bar_w, W - bx);
            const int bar_h = span > 0
                ? static_cast<int>(std::lround((data_[i] - lo) / span * (base_y - 1)))
                : (base_y - 1) / 2;
            const int h = std::max(1, std::min(bar_h, base_y - 1));
            AddContent(out, ContentKind::Fill, {}, bx, base_y - h, bw, h, st);
            // X 轴刻度标签（首点与末点，避免拥挤）。
            if (i == 0 || i == n - 1) {
                AddContent(out, ContentKind::Text, std::to_string(i + 1), bx, base_y + 1,
                           std::min(bw, 4), 1, st);
            }
        }
    }
protected:
    Size measure_content(const Constraints& c) const noexcept override {
        return Size{CellLength::cell(plot_width(c)), CellLength::cell(plot_height(c))};
    }
private:
    static std::string fmt(double v) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", v);
        return std::string(buf);
    }
    int height_ = 8;  // 默认高度，可配置/受约束收缩
    int width_ = 24;  // 默认宽度，可配置/受约束收缩
    std::vector<double> data_;
};

// ---------- 7. 简单按钮：button / checkbox / toggle ------------------------
class PushBehavior final : public Behavior {
public:
    PushBehavior(NodeHandle h, std::string_view n, Role role, std::string label)
        : Behavior(h, n, BehaviorKind::Push, role), label_(std::move(label)) {}
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const int w = std::max(1, static_cast<int>(text_width(label_).floor_units()) + 2);
        AddContent(out, ContentKind::Text, label_, 0, 0, w, 1, node_state());
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(std::max(1, static_cast<int>(text_width(label_).floor_units()) + 2)),
                    CellLength::cell(1)};
    }
private:
    std::string label_;
};

// ---------- 8. 布局容器：hbox / vbox / grid / dock -------------------------
// 容器不再画 1×1 点阵：它遍历孩子的真实尺寸，按布局模式聚合得到自身尺寸，
// 并把每个孩子摆到真实 box 上。孩子尺寸由 child_sizes_ 提供（measure 的结果）。
class ContainerBehavior final : public Behavior {
public:
    enum class Layout : std::uint8_t { HBox, VBox, Grid, Dock };

    ContainerBehavior(NodeHandle h, std::string_view n, Role role, std::size_t children)
        : Behavior(h, n, BehaviorKind::Container, role) { set_count(children); }

    void set_layout(Layout l) noexcept { layout_ = l; }
    [[nodiscard]] Layout layout() const noexcept { return layout_; }
    void set_gap(int cells) noexcept { gap_ = std::max(0, cells); }
    void set_child_size(std::size_t i, int w, int h) {
        if (child_sizes_.size() <= i) child_sizes_.resize(i + 1);
        child_sizes_[i] = {w, h};
    }
    [[nodiscard]] std::pair<int, int> child_size(std::size_t i) const noexcept {
        return i < child_sizes_.size() ? child_sizes_[i] : std::pair<int, int>{1, 1};
    }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const std::uint8_t st = node_state();
        int x = 0, y = 0;
        for (std::size_t i = 0; i < count(); ++i) {
            const auto [w, h] = child_size(i);
            if (w <= 0 || h <= 0) continue;
            int cx = x, cy = y;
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
            AddContent(out, ContentKind::Fill, {}, cx, cy, w, h, st);
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        int w = 0, h = 0;
        switch (layout_) {
            case Layout::HBox:
                w = static_cast<int>(count()) > 0 ? -gap_ : 0;
                for (std::size_t i = 0; i < count(); ++i) {
                    const auto [cw, ch] = child_size(i);
                    w += cw + gap_;
                    h = std::max(h, ch);
                }
                break;
            case Layout::VBox:
                h = static_cast<int>(count()) > 0 ? -gap_ : 0;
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
    int max_child_w() const noexcept {
        int m = 0;
        for (std::size_t i = 0; i < count(); ++i) m = std::max(m, child_size(i).first);
        return m;
    }
    int max_child_h() const noexcept {
        int m = 0;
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
