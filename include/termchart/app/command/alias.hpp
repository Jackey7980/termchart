// @concept C-07
// alias.hpp.hpp —— 命令别名
// 手工填实：把别名映射到规范命令名。
#ifndef TERMCHART_APP_COMMAND_ALIAS_HPP
#define TERMCHART_APP_COMMAND_ALIAS_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::app::command {

// 命令别名：别名到规范名。
class Alias {
public:
    // 登记一个别名。
    void set(std::string_view alias, std::string_view target) { aliases_[std::string(alias)] = target; }
    // 解析别名；未登记返回原名。
    std::string_view resolve(std::string_view alias) const {
        auto it = aliases_.find(std::string(alias));
        return it == aliases_.end() ? alias : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> aliases_;
};

}  // namespace termchart::kit::app::command

#endif  // TERMCHART_APP_COMMAND_ALIAS_HPP
