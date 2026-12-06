#include "termchart/widget/markdown.hpp"

#include <algorithm>
#include <cstdint>

#include "termchart/core/point.hpp"
#include "termchart/dsl/table_markdown.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {
namespace {

std::vector<std::string> split_lines(std::string_view source) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= source.size()) {
        const std::size_t end = source.find('\n', start);
        std::string line(source.substr(start, end == std::string_view::npos
                                                 ? std::string_view::npos
                                                 : end - start));
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(std::move(line));
        if (end == std::string_view::npos) {
            break;
        }
        start = end + 1;
    }
    return lines;
}

bool looks_like_separator(std::string_view line) {
    if (line.find('-') == std::string_view::npos) {
        return false;
    }
    return line.find('|') != std::string_view::npos;
}

std::string trim(std::string_view s) {
    const std::size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string_view::npos) {
        return {};
    }
    const std::size_t e = s.find_last_not_of(" \t\r\n");
    return std::string(s.substr(b, e - b + 1));
}

void append_table(std::vector<MarkdownLine>& out, const document::TableModel& table) {
    std::vector<std::size_t> widths(table.column_count(), 3);
    const auto measure = [&widths](const std::vector<std::string>& row) {
        for (std::size_t i = 0; i < row.size() && i < widths.size(); ++i) {
            widths[i] = std::max(widths[i], row[i].size());
        }
    };
    measure(table.header());
    for (const auto& row : table.rows()) {
        measure(row);
    }
    const auto format = [&widths](const std::vector<std::string>& row) {
        std::string text = "|";
        for (std::size_t i = 0; i < widths.size(); ++i) {
            const std::string cell = i < row.size() ? row[i] : std::string{};
            text += ' ' + cell + std::string(widths[i] - cell.size(), ' ') + " |";
        }
        return text;
    };
    out.push_back(MarkdownLine{MarkdownLineKind::Table, format(table.header())});
    std::string rule = "|";
    for (std::size_t width : widths) {
        rule += std::string(width + 2, '-') + '|';
    }
    out.push_back(MarkdownLine{MarkdownLineKind::Table, rule});
    for (const auto& row : table.rows()) {
        out.push_back(MarkdownLine{MarkdownLineKind::Table, format(row)});
    }
}

}  // namespace

std::vector<MarkdownLine> markdown_lines(std::string_view source) {
    const std::vector<std::string> lines = split_lines(source);
    std::vector<MarkdownLine> out;
    bool in_code = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& line = lines[i];
        if (line.starts_with("```")) {
            in_code = !in_code;
            continue;
        }
        if (in_code) {
            out.push_back(MarkdownLine{MarkdownLineKind::Code, line});
            continue;
        }
        if (i + 1 < lines.size() && line.find('|') != std::string::npos &&
            looks_like_separator(lines[i + 1])) {
            std::size_t end = i;
            while (end < lines.size() && lines[end].find('|') != std::string::npos) {
                ++end;
            }
            std::string block;
            for (std::size_t j = i; j < end; ++j) {
                block += lines[j];
                block += '\n';
            }
            const auto parsed = dsl::parse_markdown_table(block);
            if (parsed.has_value()) {
                append_table(out, parsed.value());
                i = end - 1;
                continue;
            }
        }
        std::size_t hashes = 0;
        while (hashes < line.size() && line[hashes] == '#') {
            ++hashes;
        }
        if (hashes > 0 && hashes <= 6 && hashes < line.size() && line[hashes] == ' ') {
            out.push_back(MarkdownLine{MarkdownLineKind::Heading, trim(line.substr(hashes + 1))});
        } else if (line.starts_with("- ") || line.starts_with("* ")) {
            out.push_back(MarkdownLine{MarkdownLineKind::List, "• " + trim(line.substr(2))});
        } else if (line.starts_with("> ")) {
            out.push_back(MarkdownLine{MarkdownLineKind::Quote, trim(line.substr(2))});
        } else {
            out.push_back(MarkdownLine{MarkdownLineKind::Text, line});
        }
    }
    return out;
}

void markdown(canvas::Canvas& canvas, Rect rect, std::string_view source,
              const ThemePalette& theme, std::size_t scroll) noexcept {
    if (rect.empty()) {
        return;
    }
    const std::vector<MarkdownLine> lines = markdown_lines(source);
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    for (std::uint32_t row = 0; row < rows; ++row) {
        const std::size_t index = scroll + row;
        if (index >= lines.size()) {
            continue;
        }
        Style style = style_fg_bg(theme.foreground, theme.background);
        switch (lines[index].kind) {
            case MarkdownLineKind::Heading:
                style = style_fg_bg(theme.accent, theme.background);
                break;
            case MarkdownLineKind::Quote:
                style = style_fg_bg(theme.info, theme.background);
                break;
            case MarkdownLineKind::Code:
            case MarkdownLineKind::Table:
                style = style_fg_bg(theme.text_dim, theme.background);
                break;
            case MarkdownLineKind::List:
            case MarkdownLineKind::Text:
                break;
        }
        canvas.draw_text(Point{rect.x, rect.y + static_cast<double>(row)}, lines[index].text,
                         style);
    }
}

}  // namespace termchart::widget
