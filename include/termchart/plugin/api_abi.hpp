// @concept C-07 —— 本文件落地：ABI 版本（保存 ABI 主版本与结构大小）
// api_abi.hpp —— ABI 版本
//   调用：ApiAbi::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::plugin {

// ABI 版本描述：跨库边界的版本与结构大小。
struct ApiAbi {
    std::uint32_t version = 1;      // ABI 版本
    std::size_t struct_size = 0;    // 调用方结构大小
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_API_ABI_HPP
