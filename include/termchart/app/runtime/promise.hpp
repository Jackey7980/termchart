// @concept C-07 —— 本文件落地：Promise 状态（记录异步计算的状态与结果）
// promise.hpp —— Promise 状态
//   调用：Promise::resolve()/reject()/state()/value()（标记完成并写入结果）；标记失败并写入原因。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_PROMISE_HPP
#define TERMCHART_APP_RUNTIME_PROMISE_HPP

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

// 异步状态：待定、已完成、已失败。
enum class AsyncState : std::uint8_t { Pending, Ready, Failed };

// Promise 状态容器：只存状态与结果字符串，不持有线程。
class Promise {
public:
    // 标记完成并写入结果。
    void resolve(std::string value) { value_ = std::move(value); state_ = AsyncState::Ready; }
    // 标记失败并写入原因。
    void reject(std::string reason) { value_ = std::move(reason); state_ = AsyncState::Failed; }
    // 当前状态。
    AsyncState state() const noexcept { return state_; }
    // 结果或原因；待定时为空串。
    const std::string& value() const noexcept { return value_; }
private:
    AsyncState state_ = AsyncState::Pending;
    std::string value_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_PROMISE_HPP
