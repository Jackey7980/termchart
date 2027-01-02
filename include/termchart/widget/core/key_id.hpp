// @concept C-01 —— 本文件落地：组件键（以 64 位 id 表示组件身份键）
// key.hpp —— 组件键
//   调用：Key::Key()/valid()/id()（用 id 构造）；默认空键。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::core {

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

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_KEY_HPP
