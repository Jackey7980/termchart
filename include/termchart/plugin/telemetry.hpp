// @concept C-07 —— 本文件落地：插件遥测（按插件名累计调用次数）
// telemetry.hpp —— 插件遥测
//   调用：Telemetry::call()/count()（记录一次调用）；查询调用次数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::plugin {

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

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_TELEMETRY_HPP
