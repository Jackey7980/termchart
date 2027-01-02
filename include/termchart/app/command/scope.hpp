// @concept C-07 —— 本文件落地：命令作用域（按作用域隔离命令表）
// scope.hpp —— 命令作用域
//   调用：Scope::add()/contains()（在作用域中登记一个命令）；命令是否在作用域中。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_SCOPE_HPP
#define TERMCHART_APP_COMMAND_SCOPE_HPP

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

// 命令作用域：作用域名到命令集合。
class Scope {
public:
    // 在作用域中登记一个命令。
    void add(std::string_view scope, std::string_view command) { scopes_[std::string(scope)][std::string(command)] = true; }
    // 命令是否在作用域中。
    bool contains(std::string_view scope, std::string_view command) const {
        auto it = scopes_.find(std::string(scope));
        return it != scopes_.end() && it->second.count(std::string(command)) != 0;
    }
private:
    std::unordered_map<std::string, std::unordered_map<std::string, bool>> scopes_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_SCOPE_HPP
