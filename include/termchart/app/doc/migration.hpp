// @concept C-11
// migration.hpp.hpp —— 文档迁移
// 手工填实：把旧版本文档文本升级到新版本。
#ifndef TERMCHART_APP_DOC_MIGRATION_HPP
#define TERMCHART_APP_DOC_MIGRATION_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::kit::app::doc {

// 文档迁移：按版本替换文本中的标记。
class Migration {
public:
    // 用目标版本构造。
    explicit Migration(std::uint32_t version) noexcept : version_(version) {}
    // 执行迁移：把 "[vN]" 标记替换为目标版本标记。
    std::string apply(std::string_view text) const {
        std::string out{text};
        const std::string old = "[v" + std::to_string(version_ - 1) + "]";
        const std::string now = "[v" + std::to_string(version_) + "]";
        std::size_t pos = 0;
        while ((pos = out.find(old, pos)) != std::string::npos) {
            out.replace(pos, old.size(), now);
            pos += now.size();
        }
        return out;
    }
    // 当前版本。
    std::uint32_t version() const noexcept { return version_; }
private:
    std::uint32_t version_;
};

}  // namespace termchart::kit::app::doc

#endif  // TERMCHART_APP_DOC_MIGRATION_HPP
