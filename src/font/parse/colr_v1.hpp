// colr_v1.hpp —— COLR version 1 Paint 图渲染器（font/parse 内部）
//
// 只依赖 font/parse 与 media/image/png 已用类型；输入为 COLR/CPAL 表字节，
// 输出与 COLR v0 相同的 TtfGlyph（直通 RGBA）。所有偏移、递归、节点数都有界。
#ifndef TERMCHART_FONT_PARSE_COLR_V1_HPP
#define TERMCHART_FONT_PARSE_COLR_V1_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {

/// 解析后的 COLR v1 头信息 + CPAL 默认调色板（RGBA）。
struct ColrV1 {
    std::vector<std::uint8_t> bytes{};
    std::vector<std::array<std::uint8_t, 4>> palette{};
    std::uint32_t base_list_off = 0;   // 相对 COLR 起点
    std::uint32_t layer_list_off = 0;  // 相对 COLR 起点，0 表示无 LayerList
    bool valid = false;
};

/// 解析 COLR v1 + CPAL；非 v1 或结构非法返回 ParseError/Unsupported。
[[nodiscard]] Result<ColrV1> parse_colr_v1(const SfntTable& colr,
                                           const SfntTable& cpal) noexcept;

/// 按 COLR v1 Paint 图渲染 base glyph；inner 提供轮廓与步进宽。
[[nodiscard]] Result<TtfGlyph> render_colr_v1(const ColrV1& data, std::uint16_t gid,
                                              double px, const FontBackend& inner) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_COLR_V1_HPP
