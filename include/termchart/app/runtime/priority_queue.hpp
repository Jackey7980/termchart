// @concept C-07 —— 本文件落地：优先队列（按整数优先级排序的任务队列）
// priority_queue.hpp —— 优先队列
//   调用：PriorityQueue::push()/pop()/size()（入队一个任务）；取出最高优先级任务；空返回空串。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_PRIORITY_QUEUE_HPP
#define TERMCHART_APP_RUNTIME_PRIORITY_QUEUE_HPP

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

// 带优先级的任务。
struct PriorityItem {
    int priority = 0;
    std::string value;
};

// 优先队列：优先级数值小者先出。
class PriorityQueue {
public:
    // 入队一个任务。
    void push(PriorityItem item) { items_.push_back(std::move(item)); }
    // 取出最高优先级任务；空返回空串。
    std::string pop() {
        if (items_.empty()) return {};
        auto best = items_.begin();
        for (auto it = items_.begin(); it != items_.end(); ++it) {
            if (it->priority < best->priority) best = it;
        }
        std::string value = std::move(best->value);
        items_.erase(best);
        return value;
    }
    // 队列长度。
    std::size_t size() const noexcept { return items_.size(); }
private:
    std::vector<PriorityItem> items_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_PRIORITY_QUEUE_HPP
