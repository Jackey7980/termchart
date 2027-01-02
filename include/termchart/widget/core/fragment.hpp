// @concept C-01 —— 本文件落地：片段标记（以 id 表示片段）
// fragment.hpp —— 片段标记
//   调用：Fragment::Fragment()/id()（用 id 构造）；底层 id。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::core {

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

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_FRAGMENT_HPP
