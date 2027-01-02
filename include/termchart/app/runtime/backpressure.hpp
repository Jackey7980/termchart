// @concept C-07 —— 本文件落地：背压水位计（按高/低水位在生产者与消费者间施加背压）
// backpressure.hpp —— 背压水位计
//   调用：Backpressure::Backpressure()/produce()/consume()/pressured()/pending()（设置高水位与低水位（低水位必须小于等于高水位））；生产一条：待处理 +1，越过高水位返回 true。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_BACKPRESSURE_HPP
#define TERMCHART_APP_RUNTIME_BACKPRESSURE_HPP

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

// 背压水位计：产出速率超过消费速率时置位。
class Backpressure {
public:
    // 设置高水位与低水位（低水位必须小于等于高水位）。
    Backpressure(std::size_t high, std::size_t low) : high_(high), low_(low) {}
    // 生产一条：待处理 +1，越过高水位返回 true。
    bool produce() { return ++pending_ > high_; }
    // 消费一条：待处理 -1，回落到低水位以下返回 true。
    bool consume() {
        if (pending_ > 0) --pending_;
        return pending_ <= low_;
    }
    // 当前是否处于背压状态。
    bool pressured() const noexcept { return pending_ > high_; }
    // 当前待处理数。
    std::size_t pending() const noexcept { return pending_; }
private:
    std::size_t high_;
    std::size_t low_;
    std::size_t pending_ = 0;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_BACKPRESSURE_HPP
