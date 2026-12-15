// test_font_cff.cpp —— OTF-CFF 后端（程序合成最小 CFF 表）
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::testing::build_font;
using termchart::testing::put_u16;
using termchart::testing::put_u32;

std::uint16_t rd16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}

std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

void number(std::vector<std::uint8_t>& out, std::int32_t v) {
    out.push_back(29);
    put_u32(out, static_cast<std::uint32_t>(v));
}

std::vector<std::uint8_t> build_cff_table() {
    const std::uint32_t charstrings_off = 29;
    std::vector<std::uint8_t> top;
    number(top, static_cast<std::int32_t>(charstrings_off));
    top.push_back(17);  // CharStrings operator

    std::vector<std::uint8_t> charstring;
    number(charstring, 200); number(charstring, 0); charstring.push_back(21);  // rmoveto
    const std::int32_t lines[8] = {200, 0, 0, 200, -200, 0, 0, -200};
    for (std::int32_t v : lines) number(charstring, v);
    charstring.push_back(5);   // rlineto
    charstring.push_back(14);  // endchar

    std::vector<std::uint8_t> cff;
    cff.push_back(1); cff.push_back(0); cff.push_back(4); cff.push_back(1);  // header
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1); cff.push_back(5);
    const char name[] = "Test";
    cff.insert(cff.end(), name, name + 4);  // Name INDEX
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + top.size()));
    cff.insert(cff.end(), top.begin(), top.end());  // Top DICT INDEX
    put_u16(cff, 0);  // String INDEX（空）
    put_u16(cff, 0);  // Global Subr INDEX（空）
    cff.resize(charstrings_off, 0);
    put_u16(cff, 3); cff.push_back(1);  // 3 个字形：.notdef / A / space
    cff.push_back(1); cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + charstring.size()));
    cff.push_back(static_cast<std::uint8_t>(1 + charstring.size()));
    cff.insert(cff.end(), charstring.begin(), charstring.end());
    return cff;
}

std::vector<std::uint8_t> build_cff_font() {
    const auto ttf = build_font();
    const std::uint16_t n = rd16(ttf, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12 + 16 * i;
        const std::uint32_t tag = rd32(ttf, e);
        if (tag == 0x676C7966u /* glyf */ || tag == 0x6C6F6361u /* loca */) continue;
        const std::uint32_t off = rd32(ttf, e + 8);
        const std::uint32_t len = rd32(ttf, e + 12);
        tables.emplace_back(tag, std::vector<std::uint8_t>(ttf.begin() + off, ttf.begin() + off + len));
    }
    tables.emplace_back(0x43464620u /* CFF  */, build_cff_table());
    std::sort(tables.begin(), tables.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<std::uint8_t> out;
    put_u32(out, 0x4F54544Fu);  // 'OTTO'
    put_u16(out, static_cast<std::uint16_t>(tables.size()));
    const unsigned selector = tables.size() >= 8 ? 3 : (tables.size() >= 4 ? 2 : 1);
    put_u16(out, static_cast<std::uint16_t>(16u * (1u << selector)));
    put_u16(out, static_cast<std::uint16_t>(selector));
    put_u16(out, static_cast<std::uint16_t>(16u * tables.size() - 16u * (1u << selector)));
    std::uint32_t off = 12 + 16 * static_cast<std::uint32_t>(tables.size());
    for (const auto& [tag, bytes] : tables) {
        put_u32(out, tag);
        put_u32(out, 0);
        put_u32(out, off);
        put_u32(out, static_cast<std::uint32_t>(bytes.size()));
        off += (static_cast<std::uint32_t>(bytes.size()) + 3) & ~3u;
    }
    for (const auto& [tag, bytes] : tables) {
        (void)tag;
        out.insert(out.end(), bytes.begin(), bytes.end());
        while (out.size() & 3u) out.push_back(0);
    }
    return out;
}

}  // namespace

TEST_CASE("font/cff: 合成 OTF-CFF 走 CFF 后端并产出轮廓与位图") {
    const auto bytes = build_cff_font();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->valid());
    CHECK(face->format_name() == "cff");
    CHECK(face->units_per_em() == doctest::Approx(1000.0));
    CHECK(face->glyph_index(U'A') == 1);
    CHECK(face->advance_units(1) == 600);
    CHECK_FALSE(face->ttf().valid());

    const auto outline = face->glyph_outline(U'A', 16.0);
    REQUIRE(outline.has_value());
    CHECK_FALSE(outline->contours.empty());
    CHECK(outline->advance_x == doctest::Approx(9.6));

    const auto bitmap = face->glyph(U'A', 16.0);
    REQUIRE(bitmap.has_value());
    CHECK(bitmap->bitmap.width() > 0);
    CHECK(bitmap->bitmap.height() > 0);
    CHECK(bitmap->bitmap.at(0, 0, 3) == 0);  // 左上角背景透明
}
