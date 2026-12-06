// markdown.hpp —— Markdown 渲染控件（薄封装，不新造解析器）
//
// 支持：ATX 标题（#..######）、无序列表（- / *）、引用（>）、围栏代码块（```），
// 以及 GitHub-Flavored 管道表格——表格走 dsl::parse_markdown_table 产出
// document::TableModel，本文件只做终端排版。其余行按原文输出。
#ifndef TERMCHART_WIDGET_MARKDOWN_HPP
#define TERMCHART_WIDGET_MARKDOWN_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

enum class MarkdownLineKind : std::uint8_t { Text, Heading, List, Quote, Code, Table };

struct MarkdownLine {
    MarkdownLineKind kind = MarkdownLineKind::Text;
    std::string text;
};

// 解析成带语义的行；表格被展开为若干 Table 行（含表头与分隔线）。
[[nodiscard]] TERMCHART_API std::vector<MarkdownLine> markdown_lines(std::string_view source);

// 绘制到画布：scroll 为从首行往下跳过的行数；退化几何只跳过绘制。
TERMCHART_API void markdown(canvas::Canvas& canvas, Rect rect, std::string_view source,
                            const ThemePalette& theme, std::size_t scroll = 0) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_MARKDOWN_HPP
