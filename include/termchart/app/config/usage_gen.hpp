// @concept C-02 —— 本文件落地：用法文本生成器（把选项说明表拼成对齐的用法文本）
// usage_gen.hpp —— 用法文本生成器
//   调用：UsageGen::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_USAGE_GEN_HPP
#define TERMCHART_APP_CONFIG_USAGE_GEN_HPP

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

// 一个选项的用法说明。
struct OptionHelp {
    std::string name;
    std::string description;
};

// 用法文本生成器：按固定两列宽度排版。
class UsageGen {
public:
    // 生成用法头 + 各选项说明；name 列宽取所有选项最大长度。
    static std::string generate(std::string_view program,
                                const std::vector<OptionHelp>& options) {
        std::size_t width = 0;
        for (const auto& o : options) width = width < o.name.size() ? o.name.size() : width;
        std::string out{"Usage: "};
        out.append(program).append(" [options]\n");
        for (const auto& o : options) {
            out.append("  --").append(o.name).append(width - o.name.size(), ' ');
            out.append("  ").append(o.description).push_back('\n');
        }
        return out;
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_USAGE_GEN_HPP
