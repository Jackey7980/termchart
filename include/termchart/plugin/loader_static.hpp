// @concept C-07
// loader_static.hpp.hpp —— 静态加载器
// 手工填实：登记静态注册的插件名。
#ifndef TERMCHART_PLUGIN_LOADER_STATIC_HPP
#define TERMCHART_PLUGIN_LOADER_STATIC_HPP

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

// 静态加载器：静态注册的插件名集合。
class LoaderStatic {
public:
    // 登记一个静态插件。
    void add(std::string_view name) { names_[std::string(name)] = true; }
    // 是否已登记。
    bool has(std::string_view name) const { return names_.count(std::string(name)) != 0; }
    // 插件数。
    std::size_t size() const noexcept { return names_.size(); }
private:
    std::unordered_map<std::string, bool> names_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_LOADER_STATIC_HPP
