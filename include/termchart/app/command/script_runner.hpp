// @concept C-07 —— 本文件落地：脚本运行器（按行执行脚本命令）
// script_runner.hpp —— 脚本运行器
//   调用：ScriptRunner::run()（运行脚本；返回成功执行行数）。
//   拒绝：空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_SCRIPT_RUNNER_HPP
#define TERMCHART_APP_COMMAND_SCRIPT_RUNNER_HPP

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

// 脚本运行器：逐行交给回调执行。
class ScriptRunner {
public:
    // 运行脚本；返回成功执行行数。
    std::size_t run(std::string_view script, std::function<bool(std::string_view)> exec) const {
        std::size_t ok = 0, pos = 0;
        while (pos < script.size()) {
            std::size_t end = script.find('\n', pos);
            if (end == std::string_view::npos) end = script.size();
            auto line = script.substr(pos, end - pos);
            pos = end + 1;
            if (!line.empty() && exec && exec(line)) ++ok;
        }
        return ok;
    }
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_SCRIPT_RUNNER_HPP
