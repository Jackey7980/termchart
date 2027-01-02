// @concept C-02 C-09 C-11
// behavior/continuous.hpp —— 连续值：slider / progress / scrollbar
// （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
// 算法逐行保留——measure/build/键位不是转发。）
#ifndef TERMCHART_WIDGET_BEHAVIOR_CONTINUOUS_HPP
#define TERMCHART_WIDGET_BEHAVIOR_CONTINUOUS_HPP

#include <algorithm>
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behavior/common.hpp"

namespace termchart::widget {

// 连续值：slider / progress / scrollbar ----------------------
/// P0 迁入的真身（§17.34.2 第 1 步），语义见文件头。
class ContinuousBehavior final : public Behavior {
public:
    /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
    ContinuousBehavior(NodeHandle h, std::string_view n, Role role,
                       double lo = 0, double hi = 100, double step = 1)
        : Behavior(h, n, BehaviorKind::Continuous, role) { set_range(lo, hi, step); }

    // 轨道宽度（格）：默认 24，可配置；既用于 build 画轨道，也用于 measure。
    void set_track_cells(int cells) noexcept { track_cells_ = std::max(2, cells); }
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    [[nodiscard]] int track_cells() const noexcept { return track_cells_; }

    // 实际轨道列数：受宽度约束收缩，但不小于 2 格（轨道 + 游标各至少 1 格）。
    [[nodiscard]] int effective_track(const Constraints& c) const noexcept {
        const int cap = c.max_w.floor_units();
        return std::max(2, std::min(track_cells_, cap));
    }

    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    void build(const BuildContext& ctx, Node& out) override {
        out.content = ContentKind::Children;
        out.role = role_;
        out.label_source = label_source_;
        out.state = node_state();
        out.text = {};
        out.children.clear();
        const std::uint8_t st = node_state();
        const int track = effective_track(ctx.constraints);
        const int filled = scale_to_cells(value_, min_, max_, track);
        // 游标必须落在合法列 0..track-1；value==max 时落在最右一列而非轨道外。
        const int pos = std::clamp(filled, 0, track - 1);
        // 轨道（Fill）+ 已填充段（Fill）+ 游标（Glyph）
        AddContent(out, ContentKind::Fill, {}, 0, 0, track, 1, st);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        if (pos > 0) AddContent(out, ContentKind::Fill, {}, 0, 0, pos, 1, st);
        /// 见类注释（P0 迁入，语义见 behaviors.hpp 头注）。
        AddContent(out, ContentKind::Glyph, "\xe2\x94\x82", pos, 0, 1, 1, st);
        out.content_version = state_version();
    }

protected:
    /// P0 迁入；语义与算法逐行保留（见 behaviors.hpp 头注）。
    Size measure_content(const Constraints& c) const noexcept override {
        return Size{CellLength::cell(effective_track(c)), CellLength::cell(1)};
    }
private:
    int track_cells_ = 24;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_CONTINUOUS_HPP
