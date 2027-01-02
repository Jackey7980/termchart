// @concept C-07 —— 本文件落地：空闲任务（按优先级排队只在空闲期执行的任务）
// idle_task.hpp —— 空闲任务
//   调用：IdleScheduler::add()/run_one()/size()（入队一个任务）；取出并运行最高优先级任务；队列空返回 false。
//   拒绝：条件不满足返回 false；空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_IDLE_TASK_HPP
#define TERMCHART_APP_RUNTIME_IDLE_TASK_HPP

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

// 空闲任务：携带优先级与可调用体。
struct IdleTask {
    int priority = 0;
    std::function<void()> run;
};

// 空闲任务队列：按优先级升序取任务。
class IdleScheduler {
public:
    // 入队一个任务。
    void add(IdleTask task) { tasks_.push_back(std::move(task)); }
    // 取出并运行最高优先级任务；队列空返回 false。
    bool run_one() {
        if (tasks_.empty()) return false;
        auto best = tasks_.begin();
        for (auto it = tasks_.begin(); it != tasks_.end(); ++it) {
            if (it->priority < best->priority) best = it;
        }
        IdleTask task = std::move(*best);
        tasks_.erase(best);
        if (task.run) task.run();
        return true;
    }
    // 队列长度。
    std::size_t size() const noexcept { return tasks_.size(); }
private:
    std::vector<IdleTask> tasks_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_IDLE_TASK_HPP
