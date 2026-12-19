// test_font_bdf.cpp —— BDF 点阵字体端到端测试
#include <doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"

namespace {

using termchart::font::FontFace;

std::vector<std::uint8_t> bytes(const char* text) {
    const std::string s(text);
    return std::vector<std::uint8_t>(s.begin(), s.end());
}

}  // namespace

TEST_CASE("font/bdf: 解析点阵、编码与步进宽") {
    const auto data = bytes(R"(STARTFONT 2.1
FONT -test-bdf
SIZE 16 75 75
FONTBOUNDINGBOX 8 16 0 -2
STARTPROPERTIES 2
FONT_ASCENT 14
FONT_DESCENT 2
ENDPROPERTIES
CHARS 2
STARTCHAR A
ENCODING 65
SWIDTH 500 0
DWIDTH 8 0
BBX 8 2 0 0
BITMAP
80
80
ENDCHAR
STARTCHAR space
ENCODING 32
DWIDTH 4 0
BBX 1 1 0 0
BITMAP
00
ENDCHAR
ENDFONT
)");
    const auto face = FontFace::from_memory(data.data(), data.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "bdf");
    CHECK(face->glyph_index(U'A') == 0);
    CHECK(face->glyph_index(U' ') == 1);
    CHECK(face->advance_units(0) == 8);
    CHECK(face->advance_units(1) == 4);

    const auto glyph = face->glyph(U'A', 16.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->bitmap.width() == 8);
    CHECK(glyph->bitmap.height() == 2);
    CHECK(glyph->bitmap.at(0, 0, 3) == 255);
    CHECK(glyph->bitmap.at(1, 0, 3) == 0);
    CHECK(glyph->bitmap.at(0, 0, 0) == 255);

    const auto outline = face->glyph_outline(U'A', 16.0);
    REQUIRE_FALSE(outline.has_value());
    CHECK(outline.error() == termchart::ErrorCode::Unsupported);
}

TEST_CASE("font/bdf: 畸形位图行返回错误") {
    const auto data = bytes(R"(STARTFONT 2.1
FONTBOUNDINGBOX 8 16 0 -2
CHARS 1
STARTCHAR A
ENCODING 65
DWIDTH 8 0
BBX 8 2 0 0
BITMAP
ZZ
80
ENDCHAR
ENDFONT
)");
    const auto face = FontFace::from_memory(data.data(), data.size());
    REQUIRE_FALSE(face.has_value());
    CHECK(face.error() == termchart::ErrorCode::ParseError);
}
