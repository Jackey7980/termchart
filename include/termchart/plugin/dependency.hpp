// @concept C-07 —— 本文件落地：依赖声明（记录插件名与版本约束）
// dependency.hpp —— 依赖声明
//   调用：Dependency::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_DEPENDENCY_HPP
#define TERMCHART_PLUGIN_DEPENDENCY_HPP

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

// 依赖声明：插件名与最低版本。
struct Dependency {
    std::string name;
    std::uint32_t min_version = 0;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_DEPENDENCY_HPP
