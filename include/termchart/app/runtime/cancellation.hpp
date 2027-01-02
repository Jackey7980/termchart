// @concept C-07 —— 本文件落地：取消令牌（协作式取消：一端请求，多端查询）
// cancellation.hpp —— 取消令牌
// 本文件：协作式取消：一端请求，多端查询。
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
