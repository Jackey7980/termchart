// @concept C-07 —— 本文件落地：作业队列（FIFO 作业队列，支持批量取走）
// job_queue.hpp —— 作业队列
//   调用：JobQueue::push()/pop()/drain()/size()（入队一个作业）；取出队首；队列空返回空串。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_JOB_QUEUE_HPP
#define TERMCHART_APP_RUNTIME_JOB_QUEUE_HPP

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

// 作业队列：先进先出的字符串作业。
class JobQueue {
public:
    // 入队一个作业。
    void push(std::string job) { queue_.emplace_back(std::move(job)); }
    // 取出队首；队列空返回空串。
    std::string pop() {
        if (queue_.empty()) return {};
        std::string job = std::move(queue_.front());
        queue_.erase(queue_.begin());
        return job;
    }
    // 取走全部作业。
    std::vector<std::string> drain() {
        auto out = std::move(queue_);
        queue_.clear();
        return out;
    }
    // 队列长度。
    std::size_t size() const noexcept { return queue_.size(); }
private:
    std::vector<std::string> queue_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_JOB_QUEUE_HPP
