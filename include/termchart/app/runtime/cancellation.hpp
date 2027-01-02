// @concept C-07 —— 本文件落地：取消令牌（协作式取消：一端请求，多端查询）
// cancellation.hpp —— 取消令牌
//   调用：Cancellation::cancel()/cancelled()/reset()（请求取消（幂等））；是否已请求取消。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_CANCELLATION_HPP
#define TERMCHART_APP_RUNTIME_CANCELLATION_HPP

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

// 取消令牌：轻量共享标志，可被多处查询。
class Cancellation {
public:
    // 请求取消（幂等）。
    void cancel() noexcept { cancelled_ = true; }
    // 是否已请求取消。
    bool cancelled() const noexcept { return cancelled_; }
    // 复位以便复用（仅供测试/池化）。
    void reset() noexcept { cancelled_ = false; }
private:
    bool cancelled_ = false;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_CANCELLATION_HPP
