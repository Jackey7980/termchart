// @concept C-07
// plugin_registry.hpp.hpp —— 插件注册表
// 手工填实：名字到描述符的注册表。
#ifndef TERMCHART_PLUGIN_PLUGIN_REGISTRY_HPP
#define TERMCHART_PLUGIN_PLUGIN_REGISTRY_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include "termchart/plugin/descriptor.hpp"

namespace termchart::kit::plugin {

// 插件注册表：名字到描述符。
class PluginRegistry {
public:
    // 登记一个插件描述符；同名返回 false。
    bool add(Descriptor desc) { return plugins_.emplace(desc.name, std::move(desc)).second; }
    // 查询描述符；未登记返回 nullptr。
    const Descriptor* find(std::string_view name) const {
        auto it = plugins_.find(std::string(name));
        return it == plugins_.end() ? nullptr : &it->second;
    }
    // 插件数。
    std::size_t size() const noexcept { return plugins_.size(); }
private:
    std::unordered_map<std::string, Descriptor> plugins_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_PLUGIN_REGISTRY_HPP
