// @concept C-07
// dependency.hpp.hpp —— 依赖声明
// 手工填实：记录插件名与版本约束。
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

namespace termchart::kit::plugin {

// 依赖声明：插件名与最低版本。
struct Dependency {
    std::string name;
    std::uint32_t min_version = 0;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_DEPENDENCY_HPP
