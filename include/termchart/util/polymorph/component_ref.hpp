// @concept C-07 —— 本文件落地：组件引用（以 64 位 id 表示组件引用）
// component_ref.hpp —— 组件引用
//   调用：ComponentRef::ComponentRef()/valid()/id()（用 id 构造）；默认构造为空引用。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_COMPONENT_REF_HPP
#define TERMCHART_UTIL_POLYMORPH_COMPONENT_REF_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::util::polymorph {

// 组件引用：64 位 id，0 表示空。
class ComponentRef {
public:
    // 用 id 构造。
    explicit constexpr ComponentRef(std::uint64_t id) noexcept : id_(id) {}
    // 默认构造为空引用。
    constexpr ComponentRef() noexcept = default;
    // 是否有效。
    constexpr bool valid() const noexcept { return id_ != 0; }
    // 底层 id。
    constexpr std::uint64_t id() const noexcept { return id_; }
private:
    std::uint64_t id_ = 0;
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_COMPONENT_REF_HPP
