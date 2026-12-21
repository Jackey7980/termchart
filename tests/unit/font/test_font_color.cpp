// test_font_color.cpp —— COLR/CPAL 彩色字形端到端测试
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "termchart/media/image/png_encode.hpp"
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

std::vector<std::uint8_t> build_sbix_font() {
    termchart::media::image::Bitmap png_source(2, 2, 4);
    for (std::uint32_t y = 0; y < 2; ++y) {
        for (std::uint32_t x = 0; x < 2; ++x) {
            png_source.set(x, y, 0, 255);
            png_source.set(x, y, 1, 0);
            png_source.set(x, y, 2, 0);
            png_source.set(x, y, 3, 255);
        }
    }
    const std::string png = termchart::media::image::encode_png(png_source);

    std::vector<std::uint8_t> sbix;
    put_u16(sbix, 1); put_u16(sbix, 0); put_u32(sbix, 1); put_u32(sbix, 12);
    const std::uint32_t strike_start = 12;
    const std::uint32_t glyph_start = strike_start + 8 + 12;
    put_u16(sbix, 16); put_u16(sbix, 72); put_u32(sbix, 2);
    put_u32(sbix, glyph_start);                              // gid0 dupe 记录
    put_u32(sbix, glyph_start + 8);                          // gid1 PNG 起点
    put_u32(sbix, glyph_start + 8 + 8 + static_cast<std::uint32_t>(png.size()));
    // glyph 0：空记录；glyph 1：PNG。
    put_u16(sbix, 0); put_u16(sbix, 0); put_u32(sbix, 0x64757065u /* dupe */);
    put_u16(sbix, 0); put_u16(sbix, 0); put_u32(sbix, 0x706E6720u /* png  */);
    sbix.insert(sbix.end(), png.begin(), png.end());

    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12 + 16 * i;
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e), std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len));
    }
    tables.emplace_back(tag4('s', 'b', 'i', 'x'), std::move(sbix));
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

std::vector<std::uint8_t> build_cbdt_font() {
    termchart::media::image::Bitmap src(2, 2, 4);
    for (std::uint32_t y = 0; y < 2; ++y) {
        for (std::uint32_t x = 0; x < 2; ++x) {
            src.set(x, y, 0, 0); src.set(x, y, 1, 255);
            src.set(x, y, 2, 0); src.set(x, y, 3, 255);
        }
    }
    const std::string png = termchart::media::image::encode_png(src);

    std::vector<std::uint8_t> cbdt;
    put_u16(cbdt, 3); put_u16(cbdt, 0);
    put_u32(cbdt, static_cast<std::uint32_t>(png.size()));
    cbdt.insert(cbdt.end(), png.begin(), png.end());

    std::vector<std::uint8_t> cblc;
    put_u16(cblc, 3); put_u16(cblc, 0); put_u32(cblc, 1);
    put_u32(cblc, 56);  // indexSubtableListOffset
    put_u32(cblc, 24);  // indexSubtableListSize
    put_u32(cblc, 1);   // numberOfIndexSubtables
    put_u32(cblc, 0);   // colorRef
    for (int i = 0; i < 24; ++i) cblc.push_back(0);  // hori + vert
    put_u16(cblc, 1); put_u16(cblc, 1);              // start/end glyph
    cblc.push_back(16); cblc.push_back(16);          // ppem
    cblc.push_back(32); cblc.push_back(0);           // bitDepth/flags
    put_u16(cblc, 1); put_u16(cblc, 1); put_u32(cblc, 8);  // entry
    put_u16(cblc, 1); put_u16(cblc, 19); put_u32(cblc, 4); // subtable header
    put_u32(cblc, 0); put_u32(cblc, 4 + static_cast<std::uint32_t>(png.size()));

    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12 + 16 * i;
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e), std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len));
    }
    tables.emplace_back(tag4('C', 'B', 'L', 'C'), std::move(cblc));
    tables.emplace_back(tag4('C', 'B', 'D', 'T'), std::move(cbdt));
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

TEST_CASE("font/color: sbix PNG strike 产出真彩位图") {
    const auto bytes = build_sbix_font();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "sbix");
    const auto glyph = face->glyph(U'A', 16.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->bitmap.width() == 2);
    CHECK(glyph->bitmap.height() == 2);
    CHECK(glyph->bitmap.at(0, 0, 0) == 255);
    CHECK(glyph->bitmap.at(0, 0, 1) == 0);
    CHECK(glyph->bitmap.at(0, 0, 2) == 0);
    CHECK(glyph->bitmap.at(0, 0, 3) == 255);
}

TEST_CASE("font/color: CBDT/CBLC format 19 PNG strike") {
    const auto bytes = build_cbdt_font();
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "cbdt");
    const auto glyph = face->glyph(U'A', 16.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->bitmap.width() == 2);
    CHECK(glyph->bitmap.height() == 2);
    CHECK(glyph->bitmap.at(0, 0, 0) == 0);
    CHECK(glyph->bitmap.at(0, 0, 1) == 255);
    CHECK(glyph->bitmap.at(0, 0, 2) == 0);
    CHECK(glyph->bitmap.at(0, 0, 3) == 255);
}
