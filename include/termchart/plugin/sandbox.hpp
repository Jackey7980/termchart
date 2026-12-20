// @concept C-07
// sandbox.hpp.hpp —— 插件沙箱
// 手工填实：按插件名记录沙箱启用状态。
#ifndef TERMCHART_PLUGIN_SANDBOX_HPP
#define TERMCHART_PLUGIN_SANDBOX_HPP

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

// 插件沙箱：按名字记录是否启用。
class Sandbox {
public:
    // 启用一个插件的沙箱。
    void enable(std::string_view name) { states_[std::string(name)] = true; }
    // 禁用一个插件的沙箱。
    void disable(std::string_view name) { states_[std::string(name)] = false; }
    // 是否启用。
    bool enabled(std::string_view name) const {
        auto it = states_.find(std::string(name));
        return it != states_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> states_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_SANDBOX_HPP
