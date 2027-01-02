// @concept C-02 —— 本文件落地：配置合并器（按 overlay 优先合并两张配置表）
// config_merge.hpp —— 配置合并器
//   调用：ConfigMerge::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::app::config {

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

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_MERGE_HPP
