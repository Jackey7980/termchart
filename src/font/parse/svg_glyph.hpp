// svg_glyph.hpp —— SVG 彩色字形表最小子集（font/parse 内部）
//
// 只解析 <svg>/<g>/<path>/<rect>/<circle>/<ellipse> 与 fill、viewBox、glyph<id>，
// 支持规范布局（version 0，10 字节头 + offsetToSVGDocIndex + reserved，
// 文档偏移相对 SVGDocumentList 起点）与 gzip 压缩文档；无脚本/CSS/外链；
// 超出子集返回 Unsupported。
#ifndef TERMCHART_FONT_PARSE_SVG_GLYPH_HPP
#define TERMCHART_FONT_PARSE_SVG_GLYPH_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {

struct SvgGlyphs {
    struct Range {
        std::uint16_t first = 0;
        std::uint16_t last = 0;
        std::uint32_t offset = 0;  // 相对 SVG 表起点的绝对偏移
        std::uint32_t length = 0;
    };
    std::vector<std::uint8_t> bytes{};
    std::vector<Range> ranges{};
    bool valid = false;
};

/// 解析规范 OpenType SVG 表（version 0）：
///   uint16 version(0) / uint32 offsetToSVGDocIndex / uint32 reserved；
///   index = numEntries(uint16) + 12 字节记录（first/last/relOffset/length），
///   relOffset 相对 index 起点。记录须按 first 升序且区间不重叠，否则 ParseError；
///   非 0 版本返回 Unsupported。
[[nodiscard]] Result<SvgGlyphs> parse_svg_table(const SfntTable& svg) noexcept;

/// 解码 SVG 文档字节：明文 XML 原样返回；以 1F 8B 开头时按 gzip 解压。
[[nodiscard]] Result<std::string> decode_svg_document(const std::uint8_t* data,
                                                      std::size_t size) noexcept;

/// 写出规范 OpenType SVG 表（version 0）。
/// records 须已按 first 升序且不重叠，否则返回空 vector；doc 为未压缩 XML 字节。
struct SvgDocRecord {
    std::uint16_t first = 0;
    std::uint16_t last = 0;
    std::vector<std::uint8_t> doc{};
};

[[nodiscard]] std::vector<std::uint8_t> build_svg_table(
    const std::vector<SvgDocRecord>& records);

[[nodiscard]] Result<TtfGlyph> render_svg_glyph(const SvgGlyphs& data, std::uint16_t gid,
                                                double px, const FontBackend& inner) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_SVG_GLYPH_HPP
