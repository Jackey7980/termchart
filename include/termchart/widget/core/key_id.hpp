// @concept C-01
// key.hpp.hpp —— 组件键
// 手工填实：以 64 位 id 表示组件身份键。
#ifndef TERMCHART_WIDGET_CORE_KEY_HPP
#define TERMCHART_WIDGET_CORE_KEY_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::widget::core {

// 组件键：64 位 id，0 表示空键。
class Key {
public:
    // 用 id 构造。
    explicit constexpr Key(std::uint64_t id) noexcept : id_(id) {}
    // 默认空键。
    constexpr Key() noexcept = default;
    // 是否有效。
    constexpr bool valid() const noexcept { return id_ != 0; }
    // 底层 id。
    constexpr std::uint64_t id() const noexcept { return id_; }
    // 相等比较。
    constexpr bool operator==(const Key&) const noexcept = default;
private:
    std::uint64_t id_ = 0;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_KEY_HPP
