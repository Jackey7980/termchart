// @concept C-06 —— 本文件落地：核心 token 注册表（规格 1.11.5 / S6.9 --verify-style，header-only）
// style_registry.hpp —— 核心 token 注册表（规格 1.11.5 / S6.9 --verify-style，header-only）
//   调用：公开符号见正文。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STYLE_REGISTRY_HPP
#define TERMCHART_WIDGET_STYLE_REGISTRY_HPP

#include <array>
#include <string_view>

namespace termchart::widget::style {

// 核心 Palette 字段（编译期固定，跨端保证）。
inline constexpr std::array<std::string_view, 11> kCoreColors{
    "fg", "bg", "muted", "accent", "accent-fg", "danger", "warning",
    "success", "info", "selection-bg", "focus-ring",
};

// 核心 Metrics 字段（改它必须重测布局）。
inline constexpr std::array<std::string_view, 6> kCoreMetrics{
    "font-size", "line-height", "pad-x", "pad-y", "border-width", "icon-size",
};

// 派生 token 是一等公民：显式设置优先于自动计算，resolve 末尾按 DAG 求值。
inline constexpr std::array<std::string_view, 4> kDerivedTokens{
    "on-accent", "hover-bg", "border-soft", "selection-alpha",
};

// 样式锚点（NodeDesc.cls 的合法取值）。
inline constexpr std::array<std::string_view, 8> kStyleClasses{
    "label", "button", "input", "list", "list-item", "menu", "overlay", "table",
};

[[nodiscard]] constexpr bool is_core_token(std::string_view name) noexcept {
    for (std::string_view token : kCoreColors) if (token == name) return true;
    for (std::string_view token : kCoreMetrics) if (token == name) return true;
    for (std::string_view token : kDerivedTokens) if (token == name) return true;
    return false;
}

[[nodiscard]] constexpr bool is_registered_class(std::string_view name) noexcept {
    for (std::string_view cls : kStyleClasses) if (cls == name) return true;
    return false;
}

}  // namespace termchart::widget::style

#endif  // TERMCHART_WIDGET_STYLE_REGISTRY_HPP
