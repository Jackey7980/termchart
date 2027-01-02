// @concept C-02 —— 本文件落地：配置版本迁移（按版本序列把旧配置升级到新版本）
// config_migration.hpp —— 配置版本迁移
//   调用：ConfigMigration::公开符号见正文。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_MIGRATION_HPP
#define TERMCHART_APP_CONFIG_CONFIG_MIGRATION_HPP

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

// 一次迁移步骤：目标版本与变换函数。
struct MigrationStep {
    std::uint32_t to_version = 0;
    std::string (*transform)(std::string_view) = nullptr;
};

// 版本化配置迁移器：按步骤顺序执行，跳到目标版本即止。
class ConfigMigration {
public:
    // 从 from 版本迁移到 to 版本；无可用步骤时原样返回。
    std::string migrate(std::string_view data, std::uint32_t from,
                        std::uint32_t to,
                        const std::vector<MigrationStep>& steps) const {
        std::string cur{data};
        for (const auto& step : steps) {
            if (step.to_version <= from || step.to_version > to) continue;
            if (step.transform) cur = step.transform(cur);
        }
        return cur;
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_MIGRATION_HPP
