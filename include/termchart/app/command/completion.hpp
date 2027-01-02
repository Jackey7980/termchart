// @concept C-07 —— 本文件落地：命令补全（按前缀列出候选命令）
// completion.hpp —— 命令补全
//   调用：Completion::add()/complete()（登记一个候选）；按前缀过滤候选。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_COMPLETION_HPP
#define TERMCHART_APP_COMMAND_COMPLETION_HPP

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

// 命令补全：登记候选并按前缀过滤。
class Completion {
public:
    // 登记一个候选。
    void add(std::string_view candidate) { candidates_.emplace_back(candidate); }
    // 按前缀过滤候选。
    std::vector<std::string> complete(std::string_view prefix) const {
        std::vector<std::string> out;
        for (const auto& c : candidates_) if (c.size() >= prefix.size() && c.substr(0, prefix.size()) == prefix) out.push_back(c);
        return out;
    }
private:
    std::vector<std::string> candidates_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_COMPLETION_HPP
