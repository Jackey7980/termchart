// @concept C-01
// fragment.hpp.hpp —— 片段标记
// 手工填实：以 id 表示片段。
#ifndef TERMCHART_WIDGET_CORE_FRAGMENT_HPP
#define TERMCHART_WIDGET_CORE_FRAGMENT_HPP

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

// 片段标记：64 位 id。
class Fragment {
public:
    // 用 id 构造。
    explicit constexpr Fragment(std::uint64_t id) noexcept : id_(id) {}
    // 底层 id。
    constexpr std::uint64_t id() const noexcept { return id_; }
private:
    std::uint64_t id_ = 0;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_FRAGMENT_HPP
