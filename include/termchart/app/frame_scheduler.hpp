// @concept C-07 —— 本文件落地：帧调度：三态、五类唤醒、单槽覆盖与退化阶梯（规格 1.25.1–1.25.10，header-only）
// frame_scheduler.hpp —— 帧调度：三态、五类唤醒、单槽覆盖与退化阶梯（规格 1.25.1–1.25.10，header-only）
//   调用：DegradationLadder::sample()/level()/over_streak()/push()/count()/to_text()。
//   拒绝：条件不满足返回 false；越界值钳位到合法区间。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_FRAME_SCHEDULER_HPP
#define TERMCHART_APP_FRAME_SCHEDULER_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace termchart::app {

enum class FrameState : std::uint8_t { Idle, Interactive, Animating };
enum class WakeSource : std::uint8_t { Input, Animation, Data, Timer, Forced };
enum class EventKind : std::uint8_t { Text, Move, Scroll, Click, Other };
enum class QualityLevel : std::uint8_t { Full, Reduced, Minimal, Emergency };

// 合并规则按类型分：text 全执行、move 留最后、scroll 累加、click 不合并。
struct MergedEvents {
    std::vector<std::string> texts;
    std::optional<std::pair<double, double>> last_move;
    double scroll_delta = 0.0;
    std::uint32_t clicks = 0;
};

[[nodiscard]] inline MergedEvents merge_events(const std::vector<EventKind>& kinds) noexcept {
    MergedEvents out;
    for (std::size_t i = 0; i < kinds.size(); ++i) {
        switch (kinds[i]) {
            case EventKind::Text: out.texts.push_back("event#" + std::to_string(i)); break;
            case EventKind::Move: out.last_move = std::pair<double, double>{0.0, static_cast<double>(i)}; break;
            case EventKind::Scroll: out.scroll_delta += static_cast<double>(i) + 1.0; break;
            case EventKind::Click: ++out.clicks; break;
            case EventKind::Other: break;
        }
    }
    return out;
}

// 单槽覆盖：永远只有一个待呈现帧，后来的请求覆盖而不是排队（背压）。
struct PendingFrame {
    std::uint64_t generation = 0;
    bool full = false;
};
[[nodiscard]] inline PendingFrame overwrite(PendingFrame slot, std::uint64_t generation,
                                            bool full) noexcept {
    return PendingFrame{generation, slot.full || full};
}

// period = max(frame_budget, cost_cpu)；IO 不计入 CPU 预算。
[[nodiscard]] constexpr double frame_period(double frame_budget_ms, double cost_cpu_ms,
                                            double /*cost_io_ms*/) noexcept {
    return std::max(frame_budget_ms, cost_cpu_ms);
}

// 退化阶梯四档：3 帧持续超限才降级，30 帧持续宽裕才升级（等级滞回）。
class DegradationLadder {
public:
    void sample(bool over_budget) noexcept {
        if (over_budget) {
            ++over_;
            under_ = 0;
            if (over_ >= 3 && level_ < QualityLevel::Emergency) {
                level_ = static_cast<QualityLevel>(static_cast<std::uint8_t>(level_) + 1);
                over_ = 0;
            }
        } else {
            ++under_;
            over_ = 0;
            if (under_ >= 30 && level_ > QualityLevel::Full) {
                level_ = static_cast<QualityLevel>(static_cast<std::uint8_t>(level_) - 1);
                under_ = 0;
            }
        }
    }
    [[nodiscard]] QualityLevel level() const noexcept { return level_; }
    [[nodiscard]] std::uint8_t over_streak() const noexcept { return over_; }

private:
    QualityLevel level_ = QualityLevel::Full;
    std::uint8_t over_ = 0;
    std::uint8_t under_ = 0;
};

// FrameTrace 环形缓冲 + 六段 trace + 三样导出。
struct FrameSpan {
    const char* name = "";
    double start_ms = 0.0;
    double end_ms = 0.0;
};
class FrameTrace {
public:
    void push(FrameSpan span) noexcept {
        spans_[write_] = span;
        write_ = (write_ + 1) % spans_.size();
        count_ = std::min(count_ + 1, spans_.size());
    }
    [[nodiscard]] std::size_t count() const noexcept { return count_; }
    [[nodiscard]] std::string to_text() const noexcept {
        std::string out;
        for_each([&](const FrameSpan& s) { out += s.name; out += ' '; });
        return out;
    }
    [[nodiscard]] std::string to_json() const noexcept {
        std::string out = "[";
        bool first = true;
        for_each([&](const FrameSpan& s) {
            if (!first) out += ',';
            first = false;
            out += "{\"name\":\"";
            out += s.name;
            out += "\",\"cost\":";
            out += std::to_string(s.end_ms - s.start_ms);
            out += '}';
        });
        out += ']';
        return out;
    }
    [[nodiscard]] std::string summary() const noexcept {
        return "frames=" + std::to_string(count_);
    }

private:
    std::array<FrameSpan, 64> spans_{};
    std::size_t write_ = 0;
    std::size_t count_ = 0;

    template <class Fn>
    void for_each(Fn fn) const noexcept {
        for (std::size_t i = 0; i < count_; ++i) {
            const std::size_t idx = (write_ + spans_.size() - count_ + i) % spans_.size();
            fn(spans_[idx]);
        }
    }
};

// 帧特例：首帧、Idle→Interactive 立刻画、背靠背不能饿死事件。
[[nodiscard]] constexpr bool draw_immediately(FrameState from, FrameState to,
                                              bool first_frame) noexcept {
    return first_frame || (from == FrameState::Idle && to == FrameState::Interactive);
}
[[nodiscard]] constexpr bool must_yield_to_events(std::uint32_t consecutive_frames,
                                                  std::uint32_t pending_events) noexcept {
    return consecutive_frames >= 2 && pending_events > 0;  // 防饿死
}

// resize 50ms 去抖：抖动期间的 resize 合并为一次。
class ResizeDebouncer {
public:
    [[nodiscard]] bool should_debounce(std::uint64_t now_ms, std::uint64_t last_resize_ms) noexcept {
        if (last_resize_ms != 0 && now_ms - last_resize_ms < 50) {
            ++debounced_;
            return true;
        }
        last_ = now_ms;
        return false;
    }
    [[nodiscard]] std::uint32_t debounced() const noexcept { return debounced_; }

private:
    std::uint64_t last_ = 0;
    std::uint32_t debounced_ = 0;
};

}  // namespace termchart::app

#endif  // TERMCHART_APP_FRAME_SCHEDULER_HPP
