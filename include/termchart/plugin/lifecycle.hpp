// @concept C-07 —— 本文件落地：插件生命周期（记录插件状态机）
// lifecycle.hpp.hpp —— 插件生命周期
// 本文件：记录插件状态机。
#ifndef TERMCHART_PLUGIN_LIFECYCLE_HPP
#define TERMCHART_PLUGIN_LIFECYCLE_HPP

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

// 插件状态：已注册、已加载、已卸载。
enum class PluginState : std::uint8_t { Registered, Loaded, Unloaded };

// 插件生命周期：按名字记录状态。
class Lifecycle {
public:
    // 设置插件状态。
    void set(std::string_view name, PluginState state) { states_[std::string(name)] = state; }
    // 查询状态；未登记返回 Registered。
    PluginState get(std::string_view name) const {
        auto it = states_.find(std::string(name));
        return it == states_.end() ? PluginState::Registered : it->second;
    }
private:
    std::unordered_map<std::string, PluginState> states_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_LIFECYCLE_HPP
