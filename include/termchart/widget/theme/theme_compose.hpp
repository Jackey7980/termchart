// @concept C-06 —— 本文件落地：主题合成（按层次合成两张主题表）
// theme_compose.hpp —— 主题合成
//   调用：ThemeCompose::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_THEME_COMPOSE_HPP
#define TERMCHART_WIDGET_THEME_THEME_COMPOSE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 主题合成：基础表加覆盖表。
class ThemeCompose {
public:
    // 合成：override 覆盖 base。
    static std::unordered_map<std::string, std::string> compose(
            const std::unordered_map<std::string, std::string>& base,
            const std::unordered_map<std::string, std::string>& override) {
        auto out = base;
        for (const auto& [k, v] : override) out[k] = v;
        return out;
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_COMPOSE_HPP
