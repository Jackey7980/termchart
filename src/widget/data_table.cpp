#include "termchart/widget/data_table.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

#include "termchart/core/point.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

void data_table(canvas::Canvas& canvas, Rect rect, const document::TableModel& model,
                std::size_t scroll, const ThemePalette& theme) noexcept {
    if (rect.empty() || model.column_count() == 0) {
        return;
    }
    const std::size_t cols = model.column_count();
    std::vector<std::size_t> widths(cols, 1);
    const auto measure = [&widths](const std::vector<std::string>& row) {
        for (std::size_t i = 0; i < row.size() && i < widths.size(); ++i) {
            widths[i] = std::max(widths[i], row[i].size());
        }
    };
    measure(model.header());
    for (const auto& row : model.rows()) {
        measure(row);
    }
    const auto format = [&widths, cols](const std::vector<std::string>& row) {
        std::string text = "|";
        for (std::size_t i = 0; i < cols; ++i) {
            const std::string cell = i < row.size() ? row[i] : std::string{};
            text += ' ' + cell + std::string(widths[i] - cell.size(), ' ') + " |";
        }
        return text;
    };
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    const Style header_style = style_fg_bg(theme.accent, theme.background);
    const Style body_style = style_fg_bg(theme.foreground, theme.background);
    const Style border_style = style_fg_bg(theme.border, theme.background);
    for (std::uint32_t row = 0; row < rows; ++row) {
        const std::uint32_t y = static_cast<std::uint32_t>(rect.y) + row;
        if (row == 0) {
            canvas.draw_text(Point{rect.x, static_cast<double>(y)}, format(model.header()),
                             header_style);
        } else if (row == 1) {
            std::string rule;
            for (std::size_t width : widths) {
                rule += '+' + std::string(width + 2, '-');
            }
            rule += '+';
            canvas.draw_text(Point{rect.x, static_cast<double>(y)}, rule, border_style);
        } else {
            const std::size_t index = scroll + (row - 2);
            if (index >= model.row_count()) {
                continue;
            }
            canvas.draw_text(Point{rect.x, static_cast<double>(y)}, format(model.rows()[index]),
                             body_style);
        }
    }
}

}  // namespace termchart::widget
