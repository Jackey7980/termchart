// test_font_fnt.cpp —— Windows FNT / FON(NE) 位图字体端到端测试
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/font/font_face.hpp"

namespace {

using termchart::font::FontFace;

void w16(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x);
    v[at + 1] = static_cast<std::uint8_t>(x >> 8);
}
void w32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>(x);
    v[at + 1] = static_cast<std::uint8_t>(x >> 8);
    v[at + 2] = static_cast<std::uint8_t>(x >> 16);
    v[at + 3] = static_cast<std::uint8_t>(x >> 24);
}
void le16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
}

std::vector<std::uint8_t> build_fnt() {
    std::vector<std::uint8_t> v(118, 0);
    w16(v, 0, 0x0200);          // dfVersion 2
    w32(v, 2, 0);               // dfSize
    w16(v, 66, 1);              // dfType = bitmap
    w16(v, 74, 8);              // dfAscent
    w16(v, 86, 0);              // dfPixWidth = 0 (proportional)
    w16(v, 88, 8);              // dfPixHeight
    v[95] = 65;                 // dfFirstChar 'A'
    v[96] = 66;                 // dfLastChar 'B'
    w16(v, 99, 1);              // dfWidthBytes
    w32(v, 113, 118);           // dfBitsOffset
    le16(v, 0); le16(v, 8); le16(v, 16);  // WORD offsets[3]
    v.push_back(0x80);
    for (int i = 0; i < 7; ++i) v.push_back(0);  // glyph 'A'
    for (int i = 0; i < 8; ++i) v.push_back(0);  // glyph 'B'
    return v;
}

std::vector<std::uint8_t> build_fon(const std::vector<std::uint8_t>& fnt) {
    std::vector<std::uint8_t> v(0x40, 0);
    v[0] = 'M'; v[1] = 'Z';
    w16(v, 0x3C, 0x40);  // e_lfanew → NE header
    const std::size_t ne = 0x40;
    v.push_back('N'); v.push_back('E');
    for (int i = 0; i < 10; ++i) v.push_back(0);  // NE 头到 res_off 字段
    w16(v, ne + 8, 12);  // resourceTableOffset（相对 NE 头）
    const std::size_t res = ne + 12;
    le16(v, 0);          // shift count
    le16(v, 6);          // RT_FONT
    le16(v, 1);          // count
    const std::uint16_t entry_size = 18;  // 2 + 4 + 12
    le16(v, entry_size);  // offset（相对 res_base）
    le16(v, static_cast<std::uint16_t>(fnt.size()));
    le16(v, 0);          // flags
    le16(v, 1);          // id
    le16(v, 0); le16(v, 0);  // handle / reserved
    v.insert(v.end(), fnt.begin(), fnt.end());
    return v;
}

}  // namespace

TEST_CASE("font/fnt: Windows FNT v2 位图与编码") {
    const auto bytes = build_fnt();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "fnt");
    CHECK(face->glyph_index(U'A') == 0);
    CHECK(face->glyph_index(U'B') == 1);
    CHECK(face->glyph_index(U'C') == 0);
    const auto g = face->glyph(U'A', 16.0);
    REQUIRE(g.has_value());
    CHECK(g->bitmap.width() == 8);
    CHECK(g->bitmap.height() == 8);
    CHECK(g->bitmap.at(0, 0, 3) == 255);
    CHECK(g->bitmap.at(1, 0, 3) == 0);
    CHECK(g->bitmap.at(0, 0, 0) == 255);
    CHECK_FALSE(face->glyph_outline(U'A', 16.0).has_value());
}

TEST_CASE("font/fon: NE 容器内嵌 FNT 资源") {
    const auto bytes = build_fon(build_fnt());
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "fon");
    CHECK(face->glyph_index(U'A') == 0);
    const auto g = face->glyph(U'A', 16.0);
    REQUIRE(g.has_value());
    CHECK(g->bitmap.width() == 8);
    CHECK(g->bitmap.height() == 8);
    CHECK(g->bitmap.at(0, 0, 3) == 255);
    CHECK(g->bitmap.at(1, 0, 3) == 0);
}
