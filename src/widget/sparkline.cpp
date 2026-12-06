#include "termchart/widget/sparkline.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "termchart/core/point.hpp"
#include "termchart/util/math.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {
namespace {

constexpr char32_t kBlocks[8] = {U'▁', U'▂', U'▃', U'▄', U'▅', U'▆', U'▇', U'█'};

}  // namespace

void sparkline(canvas::Canvas& canvas, Rect rect, std::span<const double> values,
               const ThemePalette& theme) noexcept {
    if (rect.empty() || values.empty()) {
        return;
    }
    const std::size_t width = static_cast<std::size_t>(rect.w);
    if (width == 0) {
        return;
    }
    double lo = values.front();
    double hi = values.front();
    for (double v : values) {
        if (!std::isfinite(v)) {
            continue;
        }
        lo = std::min(lo, v);
        hi = std::max(hi, v);
    }
    const double span = hi - lo;
    std::vector<double> column_sum(width, 0.0);
    std::vector<std::size_t> column_count(width, 0);
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (!std::isfinite(values[i])) {
            continue;
        }
        const std::size_t col = (i * width) / values.size();
        column_sum[col] += values[i];
        ++column_count[col];
    }
    const Style style = style_fg_bg(theme.series, theme.background);
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    for (std::size_t col = 0; col < width; ++col) {
        if (column_count[col] == 0) {
            continue;
        }
        const double avg = column_sum[col] / static_cast<double>(column_count[col]);
        const double t = span > 0.0 ? util::clamp<double>((avg - lo) / span, 0.0, 1.0) : 0.5;
        const std::size_t level = static_cast<std::size_t>(t * 7.0 + 0.5);
        const std::uint32_t x = static_cast<std::uint32_t>(rect.x) + static_cast<std::uint32_t>(col);
        for (std::uint32_t row = 0; row < rows; ++row) {
            canvas.put(x, static_cast<std::uint32_t>(rect.y) + row, kBlocks[level], style);
        }
    }
}

}  // namespace termchart::widget
