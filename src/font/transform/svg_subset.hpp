// svg_subset.hpp —— SVG 彩色表子集化内部接口（font/transform）
#ifndef TERMCHART_FONT_TRANSFORM_SVG_SUBSET_HPP
#define TERMCHART_FONT_TRANSFORM_SVG_SUBSET_HPP

#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::transform {

struct SvgSubsetRange {
    std::uint16_t first = 0;
    std::uint16_t last = 0;
    std::vector<std::uint8_t> doc{};  // 解压后的 XML 字节
};

/// 解析规范 SVG 表为区间记录（含 gzip 解压与排序/不重叠校验）。
[[nodiscard]] Result<std::vector<SvgSubsetRange>> parse_svg_ranges_for_subset(
    const std::vector<std::uint8_t>& table, std::uint16_t old_n) noexcept;

/// 子集化 SVG 表：保留选中字形、把文档内 id="glyph<old>" 重映射为
/// id="glyph<new>"、保留被引用到的非字形 id（url(#..)/href="#.." 传递闭包），
/// 重建规范 version 0 表。未保留任何字形时返回空 vector。
[[nodiscard]] Result<std::vector<std::uint8_t>> rebuild_svg_table_subset(
    const std::vector<SvgSubsetRange>& ranges, std::uint16_t old_n,
    const std::vector<std::int32_t>& old_to_new) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_SVG_SUBSET_HPP
