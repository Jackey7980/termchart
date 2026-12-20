// @concept C-07
// telemetry.hpp.hpp —— 插件遥测
// 手工填实：按插件名累计调用次数。
#ifndef TERMCHART_PLUGIN_TELEMETRY_HPP
#define TERMCHART_PLUGIN_TELEMETRY_HPP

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

// 插件遥测：按名字累计调用次数。
class Telemetry {
public:
    // 记录一次调用。
    void call(std::string_view name) { calls_[std::string(name)] += 1; }
    // 查询调用次数。
    std::uint64_t count(std::string_view name) const {
        auto it = calls_.find(std::string(name));
        return it == calls_.end() ? 0 : it->second;
    }
private:
    std::unordered_map<std::string, std::uint64_t> calls_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_TELEMETRY_HPP
