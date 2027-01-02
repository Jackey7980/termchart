// @concept C-02 —— 本文件落地：订阅标记（以 id 表示订阅）
// subscription.hpp.hpp —— 订阅标记
// 本文件：以 id 表示订阅。
#ifndef TERMCHART_WIDGET_STATE_SUBSCRIPTION_HPP
#define TERMCHART_WIDGET_STATE_SUBSCRIPTION_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::state {

// 订阅标记：64 位 id。
class Subscription {
public:
    // 用 id 构造。
    explicit constexpr Subscription(std::uint64_t id) noexcept : id_(id) {}
    // 默认空订阅。
    constexpr Subscription() noexcept = default;
    // 是否有效。
    constexpr bool valid() const noexcept { return id_ != 0; }
    // 底层 id。
    constexpr std::uint64_t id() const noexcept { return id_; }
private:
    std::uint64_t id_ = 0;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_SUBSCRIPTION_HPP
