// test_font_color.cpp —— COLR/CPAL 彩色字形端到端测试
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::font::FontFace;
using termchart::testing::build_font;
using termchart::testing::put_u16;
using termchart::testing::put_u32;

std::uint16_t rd16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}
std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) | (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) | static_cast<std::uint32_t>(v[at + 3]);
}
std::uint32_t tag4(char a, char b, char c, char d) {
    return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(b) << 16) |
           (static_cast<std::uint32_t>(c) << 8) | static_cast<std::uint32_t>(d);
}

std::vector<std::uint8_t> build_color_font() {
    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12 + 16 * i;
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e), std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len));
    }

    std::vector<std::uint8_t> colr;
    put_u16(colr, 0); put_u16(colr, 1); put_u32(colr, 14); put_u32(colr, 20); put_u16(colr, 1);
    put_u16(colr, 1); put_u16(colr, 0); put_u16(colr, 1);  // base glyph 1 → layer 0
    put_u16(colr, 1); put_u16(colr, 0);                    // layer glyph 1, palette 0

    std::vector<std::uint8_t> cpal;
    put_u16(cpal, 0); put_u16(cpal, 1); put_u16(cpal, 1); put_u16(cpal, 1);
    put_u32(cpal, 14); put_u16(cpal, 0);
    cpal.push_back(0); cpal.push_back(0); cpal.push_back(255); cpal.push_back(255);  // BGRA red

    tables.emplace_back(tag4('C', 'O', 'L', 'R'), std::move(colr));
    tables.emplace_back(tag4('C', 'P', 'A', 'L'), std::move(cpal));
    std::sort(tables.begin(), tables.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<std::uint8_t> out;
    put_u32(out, 0x00010000);
    put_u16(out, static_cast<std::uint16_t>(tables.size()));
    put_u16(out, 0); put_u16(out, 0); put_u16(out, 0);
    std::uint32_t offset = 12 + 16 * static_cast<std::uint32_t>(tables.size());
    for (const auto& [tag, bytes] : tables) {
        put_u32(out, tag); put_u32(out, 0); put_u32(out, offset);
        put_u32(out, static_cast<std::uint32_t>(bytes.size()));
        offset += (static_cast<std::uint32_t>(bytes.size()) + 3) & ~3u;
    }
    for (const auto& [tag, bytes] : tables) {
        (void)tag;
        out.insert(out.end(), bytes.begin(), bytes.end());
        while (out.size() & 3u) out.push_back(0);
    }
    return out;
}

}  // namespace

TEST_CASE("font/color: COLR/CPAL 图层着色为 RGBA") {
    const auto bytes = build_color_font();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "colr");
    const auto glyph = face->glyph(U'A', 1000.0);
    REQUIRE(glyph.has_value());
    const auto& bmp = glyph->bitmap;
    CHECK(bmp.at(101, 101, 0) == 255);
    CHECK(bmp.at(101, 101, 1) == 0);
    CHECK(bmp.at(101, 101, 2) == 0);
    CHECK(bmp.at(101, 101, 3) == 255);
    CHECK(bmp.at(0, 0, 3) == 0);
}
