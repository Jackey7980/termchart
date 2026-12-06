#include "termchart/app/loop.hpp"

#include <algorithm>
#include <chrono>
#include <utility>

#include "termchart/util/math.hpp"

namespace termchart::app {
namespace {

double default_clock() noexcept {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

}  // namespace

Loop::Loop(ClockFn clock) : clock_(std::move(clock)) {}

double Loop::now() const noexcept {
    return clock_ ? clock_() : default_clock();
}

std::uint64_t Loop::add_tick(TickFn fn) {
    if (!fn) {
        return 0;
    }
    tickers_.push_back(Ticker{next_id_, std::move(fn)});
    return next_id_++;
}

bool Loop::remove_tick(std::uint64_t id) {
    for (std::size_t i = 0; i < tickers_.size(); ++i) {
        if (tickers_[i].id == id) {
            tickers_.erase(tickers_.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}

std::uint64_t Loop::add_interval(double seconds, TimerFn fn) {
    if (!fn || !util::is_finite(seconds) || seconds <= 0.0) {
        return 0;
    }
    timers_.push_back(Timer{next_id_, seconds, seconds, std::move(fn)});
    return next_id_++;
}

std::uint64_t Loop::call_later(double seconds, TimerFn fn) {
    if (!fn || !util::is_finite(seconds) || seconds <= 0.0) {
        return 0;
    }
    timers_.push_back(Timer{next_id_, seconds, 0.0, std::move(fn)});
    return next_id_++;
}

bool Loop::remove_timer(std::uint64_t id) noexcept {
    for (std::size_t i = 0; i < timers_.size(); ++i) {
        if (timers_[i].id == id) {
            timers_.erase(timers_.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}

std::size_t Loop::timer_count() const noexcept { return timers_.size(); }

namespace {

struct DueTimer {
    std::uint64_t id;
    Loop::TimerFn fn;
};

}  // namespace

void Loop::advance_timers(double delta) {
    if (timers_.empty() || delta <= 0.0) {
        return;
    }
    std::vector<DueTimer> due;
    due.reserve(timers_.size());
    for (Timer& timer : timers_) {
        timer.remaining -= delta;
        if (timer.remaining > 0.0) {
            continue;
        }
        due.push_back(DueTimer{timer.id, timer.fn});
        if (timer.interval > 0.0) {
            timer.remaining = timer.interval;  // 重设而非累加：避免极小周期空转
        }
    }
    if (due.empty()) {
        return;
    }
    timers_.erase(std::remove_if(timers_.begin(), timers_.end(),
                                 [&due](const Timer& timer) {
                                     if (timer.interval > 0.0) {
                                         return false;
                                     }
                                     return std::any_of(due.begin(), due.end(),
                                                        [&timer](const DueTimer& d) {
                                                            return d.id == timer.id;
                                                        });
                                 }),
                  timers_.end());
    // 先更新完容器，再触发回调；回调内 add/remove 从下一帧生效，不破坏本帧遍历。
    for (const DueTimer& d : due) {
        if (d.fn) {
            d.fn();
        }
    }
}

void Loop::stop() noexcept { stopped_ = true; }

void Loop::set_max_delta(double seconds) noexcept {
    if (util::is_finite(seconds) && seconds > 0.0) {
        max_delta_ = seconds;
    }
}

std::uint64_t Loop::run(std::uint64_t max_iterations) {
    stopped_ = false;
    // 不重置 has_last_time_：跨 run() 的时间也要算 delta（先 run(1) 停顿
    // 再 run(n)，中间流逝的时间对动画是真实存在的）。
    std::uint64_t frames = 0;
    while (frames < max_iterations && !stopped_) {
        const double current = now();
        double delta = 0.0;
        if (has_last_time_) {
            delta = util::clamp<double>(current - last_time_, 0.0, max_delta_);
        }
        last_time_ = current;
        has_last_time_ = true;
        advance_timers(delta);
        // 副本上迭代：回调内 stop()/remove_tick()/add_tick() 都不影响本帧。
        const std::vector<Ticker> snapshot = tickers_;
        for (const Ticker& ticker : snapshot) {
            if (ticker.fn) {
                ticker.fn(delta);
            }
        }
        ++frames;
        ++iterations_;
    }
    return frames;
}

}  // namespace termchart::app
