// @concept C-07
// dispatch_policy.hpp.hpp —— 分发策略
// 手工填实：决定事件分发是冒泡还是捕获。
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

namespace termchart::kit::util::polymorph {

// 分发策略：捕获阶段、冒泡阶段或直通。
enum class DispatchPolicy : std::uint8_t { Capture, Bubble, Direct };

}  // namespace termchart::kit::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_DISPATCH_POLICY_HPP
