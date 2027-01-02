// @concept C-11 —— 本文件落地：呈现单入口与 diff/damage 两策略（规格 1.8.1–1.8.11 / 1.14.7 / 1.27.5，header-only）
// present.hpp —— 呈现单入口与 diff/damage 两策略（规格 1.8.1–1.8.11 / 1.14.7 / 1.27.5，header-only）
//
// 所有呈现都走 present(surface, root, strategy)，函数级特化只允许在 detail::present_impl。
// 光标不是 patch 的一部分——它单独发序列，否则每次移动光标都会污染 diff。
#ifndef TERMCHART_RENDER_PRESENT_HPP
#define TERMCHART_RENDER_PRESENT_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/buffer.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/render/damage.hpp"
#include "termchart/render/diff.hpp"

namespace termchart::render {

enum class PresentStrategy : std::uint8_t { Diff, Damage };

// 三路脏标记：贵连带便宜，便宜不连带贵（S0 的三段失效版本号对应这里）。
struct DirtyFlags {
    bool structure = false;
    bool measure = false;
    bool paint = false;
    [[nodiscard]] bool any() const noexcept { return structure || measure || paint; }
};

[[nodiscard]] constexpr DirtyFlags invalidate(DirtyFlags flags, bool structure_changed,
                                              bool size_changed, bool appearance_changed) noexcept {
    if (structure_changed) {
        flags.structure = true;
        flags.measure = true;
        flags.paint = true;
    } else if (size_changed) {
        flags.measure = true;
        flags.paint = true;
    } else if (appearance_changed) {
        flags.paint = true;
    }
    return flags;
}

[[nodiscard]] constexpr termchart::Rect union_rect(termchart::Rect a,
                                                   termchart::Rect b) noexcept {
    if (a.empty()) return b;
    if (b.empty()) return a;
    const double x = std::min(a.x, b.x), y = std::min(a.y, b.y);
    return termchart::Rect{x, y,
                           std::max(a.right(), b.right()) - x,
                           std::max(a.bottom(), b.bottom()) - y};
}

// 旧 box ∪ 新 box：只发新 box 会漏擦残影。
[[nodiscard]] inline std::vector<termchart::Rect> collect_damage(
    const std::vector<termchart::Rect>& old_boxes,
    const std::vector<termchart::Rect>& new_boxes) noexcept {
    std::vector<termchart::Rect> out;
    const std::size_t n = std::max(old_boxes.size(), new_boxes.size());
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const termchart::Rect empty{};
        out.push_back(union_rect(i < old_boxes.size() ? old_boxes[i] : empty,
                                 i < new_boxes.size() ? new_boxes[i] : empty));
    }
    return out;
}

enum class ForceFullReason : std::uint8_t { FirstFrame, Resize, DpiChange, AlternateScreen };
[[nodiscard]] constexpr bool forces_full_frame(bool first, bool resized, bool dpi_changed,
                                               bool alternate_screen) noexcept {
    return first || resized || dpi_changed || alternate_screen;
}

// --verify-damage：每 60 帧全量比对一次，报告"只报了一部分"的 damage 漏报。
class DamageVerifier {
public:
    [[nodiscard]] bool verify(const std::vector<termchart::Rect>& reported,
                              const std::vector<termchart::Rect>& full) noexcept {
        ++frames_;
        if (frames_ % 60 != 0) return true;
        last_check_ = true;
        for (const termchart::Rect& box : full) {
            if (box.empty()) continue;
            const bool covered = std::any_of(reported.begin(), reported.end(),
                                             [&](termchart::Rect r) {
                                                 return r.x <= box.x && r.y <= box.y &&
                                                        r.right() >= box.right() &&
                                                        r.bottom() >= box.bottom();
                                             });
            if (!covered) {
                last_check_ = false;
                ++misses_;
                break;
            }
        }
        return last_check_;
    }
    [[nodiscard]] std::uint32_t frames() const noexcept { return frames_; }
    [[nodiscard]] std::uint32_t misses() const noexcept { return misses_; }

private:
    std::uint32_t frames_ = 0;
    std::uint32_t misses_ = 0;
    bool last_check_ = true;
};

// 光标单独发：present 只产出序列建议，不把它塞进 patch。
struct CursorUpdate {
    bool visible = false;
    std::uint32_t row = 0;
    std::uint32_t col = 0;
};
[[nodiscard]] constexpr bool cursor_in_patch(const CursorUpdate&) noexcept {
    return false;  // 硬约束：任何实现都不许把光标混进 patch
}

// 含 RTL 字符的行：damage 退化为整行重绘（双向文本邻格会受影响）。
[[nodiscard]] inline termchart::Rect damage_for_line(double x, double y, double w, double h,
                                                     bool contains_rtl,
                                                     double full_line_width) noexcept {
    return contains_rtl ? termchart::Rect{x, y, full_line_width, h}
                        : termchart::Rect{x, y, w, h};
}

// snap 分级：绘制 snap 到整格，命中保留 1/64 定点不 snap。
[[nodiscard]] constexpr std::int32_t snap_for_draw(std::int32_t fixed) noexcept {
    return (fixed + 32) / 64;  // 绘制用最近格
}
[[nodiscard]] constexpr std::int32_t snap_for_hit(std::int32_t fixed) noexcept {
    return fixed;  // 命中不 snap
}

// 真实 diff 策略：基于 render/diff.hpp 的唯一差分算法；全部相同返回空（零输出）。
[[nodiscard]] inline std::vector<DiffRegion> diff_present(const termchart::CellBuffer& previous,
                                                          const termchart::CellBuffer& current) noexcept {
    if (identical(previous, current)) {
        return {};
    }
    return diff(previous, current);
}

// 真实 damage 策略：把差分段标进帧脏区并合并；尺寸变化直接全量标脏。
[[nodiscard]] inline std::vector<DamageTracker::RowRun> damage_present(
    const termchart::CellBuffer& previous, const termchart::CellBuffer& current,
    DamageTracker& tracker) noexcept {
    tracker.resize(current.width(), current.height());
    tracker.clear();
    if (previous.width() != current.width() || previous.height() != current.height()) {
        tracker.mark_all();
        return tracker.runs();
    }
    if (!identical(previous, current)) {
        for (const DiffRegion& region : diff(previous, current)) {
            tracker.mark_run(region.row, region.begin, region.end);
        }
    }
    return tracker.runs();
}

// 唯一特化点：新后端只特化 present_impl，不动 present()。
template <class Surface, class Root>
struct present_impl {
    static bool run(Surface&, const Root&, PresentStrategy) noexcept { return false; }
};

template <class Surface, class Root>
[[nodiscard]] bool present(Surface& surface, const Root& root, PresentStrategy strategy) noexcept {
    return present_impl<Surface, Root>::run(surface, root, strategy);
}

}  // namespace termchart::render

#endif  // TERMCHART_RENDER_PRESENT_HPP
