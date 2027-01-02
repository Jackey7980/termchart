// @concept C-02 —— 本文件落地：命令行参数解析器（把 argv 解析为选项表与位置参数，不依赖 UI 节点）
// cli_parser.hpp —— 命令行参数解析器
//   调用：CliParser::parse()（解析 argv（不含程序名）。未知裸参数进入 positional）。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CLI_PARSER_HPP
#define TERMCHART_APP_CONFIG_CLI_PARSER_HPP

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

// 解析结果：选项名到值的映射，加非选项的位置参数序列。
struct ParsedArgs {
    std::unordered_map<std::string, std::string> options;
    std::vector<std::string> positional;
};

// 无状态解析器：--key=value 与 --key value 两种写法都支持，-- 之后全是位置参数。
class CliParser {
public:
    // 解析 argv（不含程序名）。未知裸参数进入 positional。
    ParsedArgs parse(int argc, const char* const* argv) const {
        ParsedArgs out;
        bool positional_only = false;
        for (int i = 0; i < argc; ++i) {
            std::string_view arg{argv[i]};
            if (positional_only) { out.positional.emplace_back(arg); continue; }
            if (arg == "--") { positional_only = true; continue; }
            if (arg.size() > 2 && arg.substr(0, 2) == "--") {
                auto eq = arg.find('=');
                if (eq != std::string_view::npos) {
                    out.options[std::string(arg.substr(2, eq - 2))] = std::string(arg.substr(eq + 1));
                } else if (i + 1 < argc) {
                    out.options[std::string(arg.substr(2))] = argv[++i];
                } else {
                    out.options[std::string(arg.substr(2))] = "";
                }
            } else {
                out.positional.emplace_back(arg);
            }
        }
        return out;
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CLI_PARSER_HPP
