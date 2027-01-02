// @concept C-07 —— 本文件落地：插件描述符（名字、版本与 ABI 信息的描述）
// descriptor.hpp —— 插件描述符
//   调用：Descriptor::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_DESCRIPTOR_HPP
#define TERMCHART_PLUGIN_DESCRIPTOR_HPP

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

// 插件描述符：名字、版本与 ABI。
struct Descriptor {
    std::string name;
    std::uint32_t version = 0;
    std::uint32_t abi_version = 0;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_DESCRIPTOR_HPP
