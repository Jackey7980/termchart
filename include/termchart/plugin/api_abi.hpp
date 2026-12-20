// @concept C-07
// api_abi.hpp.hpp —— ABI 版本
// 手工填实：保存 ABI 主版本与结构大小。
#ifndef TERMCHART_PLUGIN_API_ABI_HPP
#define TERMCHART_PLUGIN_API_ABI_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::kit::plugin {

// ABI 版本描述：跨库边界的版本与结构大小。
struct ApiAbi {
    std::uint32_t version = 1;      // ABI 版本
    std::size_t struct_size = 0;    // 调用方结构大小
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_API_ABI_HPP
