// data_table.hpp —— 无状态即时表格控件
//
// 复用 document::TableModel（L8）作为数据契约，不在 widget 层另造表格模型。
// 列宽按"表头 + 可见行"的最大字节宽计算；scroll 为数据行起始偏移。
#ifndef TERMCHART_WIDGET_DATA_TABLE_HPP
#define TERMCHART_WIDGET_DATA_TABLE_HPP

#include <cstddef>
#include <string_view>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/document/table_model.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

void data_table(canvas::Canvas& canvas, Rect rect, const document::TableModel& model,
                std::size_t scroll, const ThemePalette& theme) noexcept;

// 数据行总高（表头 1 行 + 分隔 1 行 + 数据行），供调用方算滚动范围。
[[nodiscard]] inline std::size_t data_table_height(const document::TableModel& model) noexcept {
    return model.row_count() + 2;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_DATA_TABLE_HPP
