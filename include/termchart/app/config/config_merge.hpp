// @concept C-02
// config_merge.hpp —— 配置合并器
// 手工填实：按 overlay 优先合并两张配置表。
#ifndef TERMCHART_APP_CONFIG_CONFIG_MERGE_HPP
#define TERMCHART_APP_CONFIG_CONFIG_MERGE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::kit::app::config {

// 配置合并：overlay 的同名键覆盖 base，其余键保留。
class ConfigMerge {
public:
    // 返回合并后的新表，不修改入参。
    std::unordered_map<std::string, std::string> merge(
            const std::unordered_map<std::string, std::string>& base,
            const std::unordered_map<std::string, std::string>& overlay) const {
        auto out = base;
        for (const auto& [k, v] : overlay) out[k] = v;
        return out;
    }
};

}  // namespace termchart::kit::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_MERGE_HPP
