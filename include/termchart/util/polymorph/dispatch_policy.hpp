// @concept C-07 —— 本文件落地：分发策略（决定事件分发是冒泡还是捕获）
// dispatch_policy.hpp —— 分发策略
//   调用：公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_DISPATCH_POLICY_HPP
#define TERMCHART_UTIL_POLYMORPH_DISPATCH_POLICY_HPP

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

// 分发策略：捕获阶段、冒泡阶段或直通。
enum class DispatchPolicy : std::uint8_t { Capture, Bubble, Direct };

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_DISPATCH_POLICY_HPP
