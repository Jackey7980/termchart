#include "termchart/widget/text_area.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "termchart/core/point.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {
namespace {

std::size_t prev_codepoint(const std::string& text, std::size_t pos) noexcept {
    if (pos == 0) {
        return 0;
    }
    std::size_t p = pos - 1;
    while (p > 0 && (static_cast<unsigned char>(text[p]) & 0xC0u) == 0x80u) {
        --p;
    }
    return p;
}

std::size_t next_codepoint(const std::string& text, std::size_t pos) noexcept {
    if (pos >= text.size()) {
        return text.size();
    }
    std::size_t p = pos + 1;
    while (p < text.size() && (static_cast<unsigned char>(text[p]) & 0xC0u) == 0x80u) {
        ++p;
    }
    return p;
}

}  // namespace

TextAreaResult text_area(canvas::Canvas& canvas, Rect rect, std::vector<std::string>& lines,
                         const TextAreaInput& input, const ThemePalette& theme,
                         const ControlState& state) noexcept {
    TextAreaResult result;
    result.caret_line = std::min(input.caret_line, lines.empty() ? std::size_t{0} : lines.size() - 1);
    std::size_t& caret_line = result.caret_line;
    std::size_t& caret_col = result.caret_col;
    caret_col = std::min(input.caret_col, lines.empty() ? std::size_t{0} : lines[caret_line].size());

    if (state.enabled && !lines.empty()) {
        if (input.erase_back && caret_col > 0) {
            const std::size_t begin = prev_codepoint(lines[caret_line], caret_col);
            lines[caret_line].erase(begin, caret_col - begin);
            caret_col = begin;
            result.changed = true;
        } else if (input.erase_forward && caret_col < lines[caret_line].size()) {
            const std::size_t end = next_codepoint(lines[caret_line], caret_col);
            lines[caret_line].erase(caret_col, end - caret_col);
            result.changed = true;
        }
        if (!input.inserted.empty()) {
            std::string piece(input.inserted);
            const std::size_t newline = piece.find('\n');
            if (newline == std::string::npos) {
                lines[caret_line].insert(caret_col, piece);
                caret_col += piece.size();
            } else {
                std::string tail = piece.substr(newline + 1);
                piece.resize(newline);
                lines[caret_line].insert(caret_col, piece);
                lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(caret_line) + 1,
                             std::move(tail));
                ++caret_line;
                caret_col = 0;
            }
            result.changed = true;
        }
    }
    result.submitted = state.enabled && input.submit;

    if (!rect.empty()) {
        const Style text_style = style_fg_bg(theme.foreground, theme.background);
        const Style caret_style = style_fg_bg(theme.accent, theme.highlight_bg);
        const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
        for (std::uint32_t row = 0; row < rows && row < lines.size(); ++row) {
            canvas.draw_text(Point{rect.x, rect.y + static_cast<double>(row)}, lines[row],
                             text_style);
        }
        if (rows > 0 && !lines.empty() && caret_line < rows &&
            caret_col <= lines[caret_line].size()) {
            canvas.put(static_cast<std::uint32_t>(rect.x) + static_cast<std::uint32_t>(caret_col),
                       static_cast<std::uint32_t>(rect.y) + static_cast<std::uint32_t>(caret_line),
                       U'▏', caret_style);
        }
    }
    return result;
}

}  // namespace termchart::widget
