// @concept C-07 —— 本文件落地：命令别名（把别名映射到规范命令名）
// alias.hpp —— 命令别名
//   调用：Alias::set()/resolve()（登记一个别名）；解析别名；未登记返回原名。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::app::command {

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

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_ALIAS_HPP
