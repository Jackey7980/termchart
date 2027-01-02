// @concept C-07 —— 本文件落地：分发策略（决定事件分发是冒泡还是捕获）
// dispatch_policy.hpp.hpp —— 分发策略
// 本文件：决定事件分发是冒泡还是捕获。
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
