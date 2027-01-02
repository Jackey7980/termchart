// @concept C-02 —— 本文件落地：配置差异比较（逐键比较两个配置表，产出增/删/改三类变更）
// config_diff.hpp —— 配置差异比较
//   调用：ConfigDiff::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_DIFF_HPP
#define TERMCHART_APP_CONFIG_CONFIG_DIFF_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::config {

// 一条配置变更：路径、旧值、新值。空旧值表示新增，空新值表示删除。
struct ConfigChange {
    std::string key;
    std::string old_value;
    std::string new_value;
};

// 配置差异：只比较键值，不解释语义。
class ConfigDiff {
public:
    // 计算从 old 到 new 的变更列表。
    std::vector<ConfigChange> compare(
            const std::unordered_map<std::string, std::string>& old_cfg,
            const std::unordered_map<std::string, std::string>& new_cfg) const {
        std::vector<ConfigChange> out;
        for (const auto& [k, v] : new_cfg) {
            auto it = old_cfg.find(k);
            if (it == old_cfg.end()) out.push_back({k, "", v});
            else if (it->second != v) out.push_back({k, it->second, v});
        }
        for (const auto& [k, v] : old_cfg) {
            if (new_cfg.find(k) == new_cfg.end()) out.push_back({k, v, ""});
        }
        return out;
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_DIFF_HPP
