// @concept C-07 —— 本文件落地：时间轮（按槽位分桶管理超时任务）
// timer_wheel.hpp —— 时间轮
//   调用：TimerWheel::TimerWheel()/add()/advance()（用槽位数构造）；在当前槽之后 delay 个槽位安排任务。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_TIMER_WHEEL_HPP
#define TERMCHART_APP_RUNTIME_TIMER_WHEEL_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 时间轮：槽位数固定，任务按到期槽位分桶。
class TimerWheel {
public:
    // 用槽位数构造。
    explicit TimerWheel(std::size_t slots) : slots_(slots ? slots : 1) {
        buckets_.resize(slots_);
    }
    // 在当前槽之后 delay 个槽位安排任务。
    void add(std::size_t delay, std::function<void()> task) {
        std::size_t idx = (cursor_ + delay) % slots_;
        buckets_[idx].push_back(std::move(task));
    }
    // 推进一格并执行该槽任务，返回执行数。
    std::size_t advance() {
        auto& bucket = buckets_[cursor_];
        std::size_t n = bucket.size();
        for (auto& task : bucket) if (task) task();
        bucket.clear();
        cursor_ = (cursor_ + 1) % slots_;
        return n;
    }
private:
    std::size_t slots_;
    std::size_t cursor_ = 0;
    std::vector<std::vector<std::function<void()>>> buckets_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_TIMER_WHEEL_HPP
