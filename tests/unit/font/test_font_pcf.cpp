// test_font_pcf.cpp —— X11 PCF 点阵字体端到端测试
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/font/font_face.hpp"

namespace {

using termchart::font::FontFace;

void le16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
}
void le32(std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x >> 16));
    v.push_back(static_cast<std::uint8_t>(x >> 24));
}
void toc(std::vector<std::uint8_t>& v, std::uint32_t type, std::uint32_t size,
         std::uint32_t offset) {
    le32(v, type); le32(v, 0); le32(v, size); le32(v, offset);
}
void metric(std::vector<std::uint8_t>& v, std::int16_t lsb, std::int16_t width,
            std::int16_t ascent) {
    le16(v, static_cast<std::uint16_t>(lsb));
    le16(v, 0);  // rsb
    le16(v, static_cast<std::uint16_t>(width));
    le16(v, static_cast<std::uint16_t>(ascent));
    le16(v, 0);  // descent
    le16(v, 0);  // attributes
}

std::vector<std::uint8_t> build_pcf(bool bad_toc = false) {
    std::vector<std::uint8_t> out;
    out.insert(out.end(), {0x01, 'f', 'c', 'p'});
    le32(out, 3);  // table_count
    const std::uint32_t m_off = 8 + 48;
    const std::uint32_t b_off = m_off + 32;
    const std::uint32_t e_off = b_off + 52;
    toc(out, 1u << 2, 32, m_off);   // PCF_METRICS
    toc(out, 1u << 3, 52, b_off);   // PCF_BITMAPS
    toc(out, 1u << 5, 18, e_off);   // PCF_BDF_ENCODINGS

    // METRICS @m_off
    le32(out, 0); le32(out, 2);
    metric(out, 0, 8, 8);
    metric(out, 0, 4, 8);

    // BITMAPS @b_off (pad=0, MSB first)
    le32(out, 0); le32(out, 2);
    le32(out, 0); le32(out, 8); le32(out, 16);  // offsets[3]
    le32(out, 16); le32(out, 16); le32(out, 16); le32(out, 16);  // bitmapSizes[4]
    out.push_back(0x80); for (int i = 0; i < 7; ++i) out.push_back(0);  // glyph 0
    for (int i = 0; i < 8; ++i) out.push_back(0);                        // glyph 1

    // ENCODINGS @e_off
    le32(out, 0);
    le16(out, 65); le16(out, 66);  // min/max char_or_byte2
    le16(out, 0); le16(out, 0);    // min/max byte1
    le16(out, 0);                  // default_char
    le16(out, 0); le16(out, 1);    // glyph indices
    if (bad_toc) out[8 + 15] = 0xFF;  // 破坏首表 offset 最高字节
    return out;
}

}  // namespace

TEST_CASE("font/pcf: 解析点阵、编码与步进宽") {
    const auto bytes = build_pcf();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "pcf");
    CHECK(face->glyph_index(U'A') == 0);
    CHECK(face->glyph_index(U'B') == 1);
    CHECK(face->glyph_index(U'C') == 0);
    CHECK(face->advance_units(0) == 8);
    CHECK(face->advance_units(1) == 4);

    const auto g = face->glyph(U'A', 16.0);
    REQUIRE(g.has_value());
    CHECK(g->bitmap.width() == 8);
    CHECK(g->bitmap.height() == 8);
    CHECK(g->bitmap.at(0, 0, 3) == 255);
    CHECK(g->bitmap.at(1, 0, 3) == 0);
    CHECK(g->bitmap.at(0, 0, 0) == 255);
    CHECK_FALSE(face->glyph_outline(U'A', 16.0).has_value());
}

TEST_CASE("font/pcf: 坏 TOC 偏移返回 ParseError") {
    const auto bytes = build_pcf(true);
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE_FALSE(face.has_value());
    CHECK(face.error() == termchart::ErrorCode::ParseError);
}
