// @concept C-07 —— 本文件落地：命令序列化（把命令与参数拼成文本）
// serialization.hpp —— 命令序列化
//   调用：Serialization::serialize()（序列化为 "cmd arg1 arg2"）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_SERIALIZATION_HPP
#define TERMCHART_APP_COMMAND_SERIALIZATION_HPP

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

// 命令序列化：命令名 + 参数列表。
class Serialization {
public:
    // 序列化为 "cmd arg1 arg2"。
    static std::string serialize(std::string_view cmd, const std::vector<std::string>& args) {
        std::string out{cmd};
        for (const auto& arg : args) out.append(" ").append(arg);
        return out;
    }
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_SERIALIZATION_HPP
