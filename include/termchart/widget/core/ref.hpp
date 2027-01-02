// @concept C-01 —— 本文件落地：引用标记（以 64 位 id 表示组件引用）
// ref.hpp —— 引用标记
//   调用：Ref::Ref()/valid()/id()（用 id 构造）；默认空引用。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_REF_HPP
#define TERMCHART_WIDGET_CORE_REF_HPP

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

// 引用标记：64 位 id。
class Ref {
public:
    // 用 id 构造。
    explicit constexpr Ref(std::uint64_t id) noexcept : id_(id) {}
    // 默认空引用。
    constexpr Ref() noexcept = default;
    // 是否有效。
    constexpr bool valid() const noexcept { return id_ != 0; }
    // 底层 id。
    constexpr std::uint64_t id() const noexcept { return id_; }
private:
    std::uint64_t id_ = 0;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_REF_HPP
