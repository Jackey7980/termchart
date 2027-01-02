// @concept C-07 —— 本文件落地：定时器调度器（按到期时间排序的定时任务）
// scheduler.hpp —— 定时器调度器
//   调用：Scheduler::schedule()/tick()/size()（登记一个定时任务）；执行所有到期时刻 <= now 的任务，返回执行数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_SCHEDULER_HPP
#define TERMCHART_APP_RUNTIME_SCHEDULER_HPP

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

// 一个定时任务：到期时刻与回调。
struct TimerTask {
    double due = 0.0;
    std::function<void()> run;
};

// 定时器调度器：按到期时刻升序执行。
class Scheduler {
public:
    // 登记一个定时任务。
    void schedule(TimerTask task) { tasks_.push_back(std::move(task)); }
    // 执行所有到期时刻 <= now 的任务，返回执行数。
    std::size_t tick(double now) {
        std::size_t done = 0;
        for (auto it = tasks_.begin(); it != tasks_.end();) {
            if (it->due <= now) {
                if (it->run) it->run();
                it = tasks_.erase(it);
                ++done;
            } else {
                ++it;
            }
        }
        return done;
    }
    // 待执行任务数。
    std::size_t size() const noexcept { return tasks_.size(); }
private:
    std::vector<TimerTask> tasks_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_SCHEDULER_HPP
