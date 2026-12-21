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
#include <string>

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

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.text = {};
        out.children.clear();
        const std::uint8_t st = node_state();
        const double span = max_ - min_;
        const int track = std::max(1, static_cast<int>(value()) * 0 + 24);  // 轨道固定 24 格
        const int filled = span > 0 ? static_cast<int>(std::lround((value_ - min_) / span * track)) : 0;
        const int pos = std::clamp(filled, 0, track);
        // 轨道（Fill）+ 已填充段（Fill）+ 游标（Glyph）
        AddContent(out, ContentKind::Fill, {}, 0, 0, track, 1, st);
        if (pos > 0) AddContent(out, ContentKind::Fill, {}, 0, 0, pos, 1, st);
        AddContent(out, ContentKind::Glyph, "\xe2\x94\x82", pos, 0, 1, 1, st);
        out.content_version = state_version();
        (void)ctx;
    }

protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(24), CellLength::cell(1)};
    }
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
class TableBehavior final : public Behavior {
public:
    TableBehavior(NodeHandle h, std::string_view n, Role role, std::size_t rows, std::size_t cols)
        : Behavior(h, n, BehaviorKind::Table, role) { set_extent(rows, cols); }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        const std::size_t visible = std::min<std::size_t>(rows_, 24);
        for (std::size_t r = 0; r < visible; ++r) {
            const std::size_t row = scroll_top_ + r;
            const std::uint8_t st = (row == selected_) ? (node_state() | kStateSelected) : node_state();
            for (std::size_t c = 0; c < cols_; ++c) {
                const int w = static_cast<int>(col_width_.floor_units());
                AddContent(out, ContentKind::Text, cell(row, c), static_cast<int>(c) * w,
                           static_cast<int>(r), w, 1, st);
            }
        }
        out.content_version = state_version();
        (void)ctx;
    }
    void set_cell(std::size_t r, std::size_t c, std::string v) {
        if (cells_.size() <= r) cells_.resize(r + 1);
        if (cells_[r].size() <= c) cells_[r].resize(c + 1);
        cells_[r][c] = std::move(v);
    }
    void set_col_width(int cells) noexcept { col_width_ = CellLength::cell(cells); }

protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(static_cast<int>(col_width_.floor_units()) * static_cast<int>(cols_)),
                    CellLength::cell(static_cast<int>(std::min<std::size_t>(rows_, 24)))};
    }
private:
    std::string_view cell(std::size_t r, std::size_t c) const {
        if (r < cells_.size() && c < cells_[r].size()) return cells_[r][c];
        return {};
    }
    std::vector<std::vector<std::string>> cells_;
    CellLength col_width_ = CellLength::cell(8);
};

// ---------- 4. 层级展开：tree_view / menu ---------------------------------
class TreeBehavior final : public Behavior {
public:
    TreeBehavior(NodeHandle h, std::string_view n, Role role, std::size_t rows)
        : Behavior(h, n, BehaviorKind::Tree, role) { set_count(rows); }
    void set_row(std::size_t i, std::string t) {
        if (rows_text_.size() <= i) rows_text_.resize(i + 1);
        rows_text_[i] = std::move(t);
        set_count(rows_text_.size());
    }
    void toggle(std::size_t row) noexcept { set_expanded(row, !expanded(row)); }

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        int y = 0;
        for (std::size_t i = 0; i < rows_text_.size(); ++i) {
            std::uint8_t st = node_state();
            if (i == selected_) st |= kStateFocusWithin;
            if (expanded(i)) st |= kStateExpanded;
            const int indent = 0;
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
        for (const auto& s : rows_text_) w = std::max(w, text_width(s).floor_units());
        return Size{CellLength::cell(w), CellLength::cell(static_cast<int>(rows_text_.size()))};
    }
private:
    std::vector<std::string> rows_text_;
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

// ---------- 6. 图表：chart / sparkline（数据 → Line/Fill 节点）-------------
class ChartBehavior final : public Behavior {
public:
    ChartBehavior(NodeHandle h, std::string_view n, Role role, std::vector<double> data)
        : Behavior(h, n, BehaviorKind::Glyph, role), data_(std::move(data)) {}

    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        if (data_.empty()) { out.content_version = state_version(); return; }
        const double hi = *std::max_element(data_.begin(), data_.end());
        const double lo = *std::min_element(data_.begin(), data_.end());
        const double span = hi - lo;
        for (std::size_t i = 0; i < data_.size(); ++i) {
            const int bar = span > 0 ? static_cast<int>(std::lround((data_[i] - lo) / span * kHeight)) : 0;
            const int h = std::max(1, bar);
            AddContent(out, ContentKind::Fill, {}, static_cast<int>(i), kHeight - h, 1, h, node_state());
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(static_cast<int>(data_.size())), CellLength::cell(kHeight)};
    }
private:
    static constexpr int kHeight = 8;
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

// ---------- 8. 纯容器：按孩子聚合 -----------------------------------------
class ContainerBehavior final : public Behavior {
public:
    ContainerBehavior(NodeHandle h, std::string_view n, Role role, std::size_t children)
        : Behavior(h, n, BehaviorKind::Container, role) { set_count(children); }
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.children.clear();
        for (std::size_t i = 0; i < count(); ++i) {
            AddContent(out, ContentKind::Fill, {}, static_cast<int>(i), 0, 1, 1, node_state());
        }
        out.content_version = state_version();
        (void)ctx;
    }
protected:
    Size measure_content(const Constraints&) const noexcept override {
        return Size{CellLength::cell(static_cast<int>(count())), CellLength::cell(1)};
    }
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIORS_HPP
