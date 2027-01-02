// @concept C-07 —— 本文件落地：命令宏（把宏名展开为命令序列）
// macro.hpp —— 命令宏
//   调用：Macro::define()/expand()（定义一个宏）；展开宏；未定义返回空序列。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_MACRO_HPP
#define TERMCHART_APP_COMMAND_MACRO_HPP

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

// 命令宏：宏名到命令序列。
class Macro {
public:
    // 定义一个宏。
    void define(std::string_view name, std::vector<std::string> commands) { macros_[std::string(name)] = std::move(commands); }
    // 展开宏；未定义返回空序列。
    const std::vector<std::string>* expand(std::string_view name) const {
        auto it = macros_.find(std::string(name));
        return it == macros_.end() ? nullptr : &it->second;
    }
private:
    std::unordered_map<std::string, std::vector<std::string>> macros_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_MACRO_HPP
