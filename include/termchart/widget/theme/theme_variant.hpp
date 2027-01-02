// @concept C-06 —— 本文件落地：主题变体（保存变体名与基主题名）
// theme_variant.hpp —— 主题变体
//   调用：ThemeVariant::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP
#define TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP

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

// 主题变体：变体名与基主题名。
struct ThemeVariant {
    std::string name;
    std::string base;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP
