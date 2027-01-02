// @concept C-06 —— 本文件落地：主题聚合 + 按名取用（header-only）
// theme.hpp —— 主题聚合 + 按名取用（header-only）
//   调用：Theme::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_COLOR_THEME_HPP
#define TERMCHART_COLOR_THEME_HPP

#include <string>
#include <string_view>

#include "termchart/color/theme_dark.hpp"
#include "termchart/color/theme_light.hpp"
#include "termchart/color/theme_mono.hpp"
#include "termchart/color/theme_palette.hpp"

namespace termchart::color {

// 主题 = 名字 + 色板。
struct Theme {
    std::string name;
    ThemePalette palette;
};

// 按名取主题；未知名回落 dark。
[[nodiscard]] inline Theme theme_by_name(std::string_view name) noexcept {
    if (name == "light") {
        return Theme{"light", kLightTheme};
    }
    if (name == "mono") {
        return Theme{"mono", kMonoTheme};
    }
    return Theme{"dark", kDarkTheme};
}

}  // namespace termchart::color

#endif  // TERMCHART_COLOR_THEME_HPP
