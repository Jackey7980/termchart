// test_font_color.cpp —— COLR/CPAL 彩色字形端到端测试
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/svg_glyph.hpp"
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
void put_u24(std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 16));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x));
}
void put_i16(std::vector<std::uint8_t>& v, std::int16_t x) {
    put_u16(v, static_cast<std::uint16_t>(x));
}

std::vector<std::uint8_t> assemble_font(
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables) {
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

std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> base_tables() {
    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e),
                            std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len));
    }
    return tables;
}

std::vector<std::uint8_t> default_cpal() {
    std::vector<std::uint8_t> cpal;
    put_u16(cpal, 0); put_u16(cpal, 1); put_u16(cpal, 1); put_u16(cpal, 1);
    put_u32(cpal, 14); put_u16(cpal, 0);
    cpal.push_back(0); cpal.push_back(0); cpal.push_back(255); cpal.push_back(255);  // BGRA red
    return cpal;
}

std::vector<std::uint8_t> build_color_font() {
    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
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
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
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
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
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

std::vector<std::uint8_t> build_colr_v1_table() {
    std::vector<std::uint8_t> colr;
    put_u16(colr, 1); put_u16(colr, 0);
    put_u32(colr, 0); put_u32(colr, 0); put_u16(colr, 0);
    put_u32(colr, 34);  // baseGlyphListOffset
    put_u32(colr, 0); put_u32(colr, 0); put_u32(colr, 0); put_u32(colr, 0);
    // BaseGlyphList @34
    put_u32(colr, 1);
    put_u16(colr, 1); put_u32(colr, 10);  // glyphID=1, paintOffset=10
    // PaintGlyph @44: fmt=10, child at +6, glyphID=1
    colr.push_back(10); put_u24(colr, 6); put_u16(colr, 1);
    // PaintSolid @50: fmt=2, paletteIndex=0, alpha=1.0
    colr.push_back(2); put_u16(colr, 0); put_i16(colr, 0x4000);
    return colr;
}

TEST_CASE("font/color: COLR v1 PaintGlyph + PaintSolid") {
    auto tables = base_tables();
    tables.emplace_back(tag4('C', 'O', 'L', 'R'), build_colr_v1_table());
    tables.emplace_back(tag4('C', 'P', 'A', 'L'), default_cpal());
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "colr-v1");
    const auto glyph = face->glyph(U'A', 1000.0);
    REQUIRE(glyph.has_value());
    REQUIRE_FALSE(glyph->bitmap.empty());
    bool saw_red = false;
    for (std::uint32_t y = 0; y < glyph->bitmap.height(); ++y) {
        for (std::uint32_t x = 0; x < glyph->bitmap.width(); ++x) {
            if (glyph->bitmap.at(x, y, 3) == 255) {
                CHECK(glyph->bitmap.at(x, y, 0) == 255);
                CHECK(glyph->bitmap.at(x, y, 1) == 0);
                CHECK(glyph->bitmap.at(x, y, 2) == 0);
                saw_red = true;
            }
        }
    }
    CHECK(saw_red);
}

TEST_CASE("font/color: COLR v1 图层 + 变换 + 线性渐变") {
    // 偏移表：BaseGlyphList@34, PaintColrLayers@44, LayerList@50,
    //         PaintTransform@58, PaintGlyph@75, PaintLinearGradient@81, ColorLine@97
    std::vector<std::uint8_t> colr;
    put_u16(colr, 1); put_u16(colr, 0);
    put_u32(colr, 0); put_u32(colr, 0); put_u16(colr, 0);
    put_u32(colr, 34);  // baseGlyphListOffset
    put_u32(colr, 50);  // layerListOffset
    put_u32(colr, 0); put_u32(colr, 0); put_u32(colr, 0);
    // BaseGlyphList @34 (10B)
    put_u32(colr, 1);
    put_u16(colr, 1); put_u32(colr, 10);  // glyphID=1, root PaintColrLayers @44
    // PaintColrLayers @44 (6B): fmt=1, numLayers=1, firstLayerIndex=0
    colr.push_back(1); colr.push_back(1); put_u32(colr, 0);
    // LayerList @50 (8B): numLayers=1, paintOffset[0]=8 (→ @58)
    put_u32(colr, 1); put_u32(colr, 8);
    // PaintTransform @58 (17B): fmt=12, paintOffset=17 (→ @75), identity
    colr.push_back(12); put_u32(colr, 17);
    put_i16(colr, 16384); put_i16(colr, 0); put_i16(colr, 0);
    put_i16(colr, 16384); put_i16(colr, 0); put_i16(colr, 0);
    // PaintGlyph @75 (6B): fmt=10, paintOffset=6 (→ @81), glyphID=1
    colr.push_back(10); put_u24(colr, 6); put_u16(colr, 1);
    // PaintLinearGradient @81 (16B): fmt=4, colorLineOffset=16 (→ @97)
    colr.push_back(4); put_u24(colr, 16);
    put_i16(colr, 200); put_i16(colr, 0);
    put_i16(colr, 400); put_i16(colr, 0);
    put_i16(colr, 200); put_i16(colr, 200);
    // ColorLine @97 (15B): pad, 2 stops
    colr.push_back(0); put_u16(colr, 2);
    put_i16(colr, 0); put_u16(colr, 0); put_i16(colr, 0x4000);
    put_i16(colr, 0x4000); put_u16(colr, 1); put_i16(colr, 0x4000);

    std::vector<std::uint8_t> cpal = default_cpal();
    cpal.push_back(0); cpal.push_back(255); cpal.push_back(0); cpal.push_back(255);  // entry1 green
    cpal[3] = 2;  // numPaletteEntries=2
    cpal[7] = 2;  // numColorRecords=2

    auto tables = base_tables();
    tables.emplace_back(tag4('C', 'O', 'L', 'R'), std::move(colr));
    tables.emplace_back(tag4('C', 'P', 'A', 'L'), std::move(cpal));
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    const auto glyph = face->glyph(U'A', 1000.0);
    REQUIRE(glyph.has_value());
    REQUIRE_FALSE(glyph->bitmap.empty());
    int reddish = 0, greenish = 0;
    for (std::uint32_t y = 0; y < glyph->bitmap.height(); ++y) {
        for (std::uint32_t x = 0; x < glyph->bitmap.width(); ++x) {
            if (glyph->bitmap.at(x, y, 3) == 255) {
                if (glyph->bitmap.at(x, y, 0) > glyph->bitmap.at(x, y, 1)) ++reddish;
                if (glyph->bitmap.at(x, y, 1) > glyph->bitmap.at(x, y, 0)) ++greenish;
            }
        }
    }
    CHECK(reddish > 0);
    CHECK(greenish > 0);
}

TEST_CASE("font/color: COLR v1 环检测与坏偏移不崩溃") {
    // PaintColrGlyph 自引用（环）+ 越界 baseGlyphListOffset
    std::vector<std::uint8_t> colr;
    put_u16(colr, 1); put_u16(colr, 0);
    put_u32(colr, 0); put_u32(colr, 0); put_u16(colr, 0);
    put_u32(colr, 34);  // baseGlyphListOffset
    put_u32(colr, 0); put_u32(colr, 0); put_u32(colr, 0); put_u32(colr, 0);
    put_u32(colr, 1);
    put_u16(colr, 1); put_u32(colr, 10);  // root @44: PaintColrGlyph(gid=1)
    colr.push_back(11); put_u16(colr, 1);  // 指向自身 → 环
    auto tables = base_tables();
    tables.emplace_back(tag4('C', 'O', 'L', 'R'), colr);
    tables.emplace_back(tag4('C', 'P', 'A', 'L'), default_cpal());
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    const auto glyph = face->glyph(U'A', 16.0);  // 必须终止且为空，不死循环
    if (glyph.has_value()) {
        CHECK(glyph->bitmap.empty());
    }

    // 坏 baseGlyphListOffset（越界）：按规范忽略坏 COLR，回退灰度而非崩溃
    std::vector<std::uint8_t> bad = build_colr_v1_table();
    bad[14] = 0x7F; bad[15] = 0xFF; bad[16] = 0xFF; bad[17] = 0xFF;
    auto t2 = base_tables();
    t2.emplace_back(tag4('C', 'O', 'L', 'R'), std::move(bad));
    t2.emplace_back(tag4('C', 'P', 'A', 'L'), default_cpal());
    const auto b2 = assemble_font(std::move(t2));
    const auto f2 = FontFace::from_memory(b2.data(), b2.size());
    REQUIRE(f2.has_value());
    CHECK(f2->format_name() != "colr-v1");
    const auto g2 = f2->glyph(U'A', 16.0);
    CHECK(g2.has_value());
}

TEST_CASE("font/color: EBDT/EBLC 单色内嵌位图") {
    std::vector<std::uint8_t> eblc;
    put_u16(eblc, 2); put_u16(eblc, 0); put_u32(eblc, 1);  // header
    put_u32(eblc, 56);   // indexSubtableListOffset
    put_u32(eblc, 24);   // indexSubtableListSize
    put_u32(eblc, 1);    // numberOfIndexSubtables
    put_u32(eblc, 0);    // colorRef
    for (int i = 0; i < 24; ++i) eblc.push_back(0);  // hori + vert
    put_u16(eblc, 1); put_u16(eblc, 1);              // start/end glyph
    eblc.push_back(16); eblc.push_back(16);          // ppem
    eblc.push_back(1);  eblc.push_back(0);           // bitDepth=1, flags
    put_u16(eblc, 1); put_u16(eblc, 1); put_u32(eblc, 8);  // IndexSubtableArray entry
    put_u16(eblc, 1); put_u16(eblc, 1); put_u32(eblc, 0);  // IndexSubHeader fmt1, imageFormat1
    put_u32(eblc, 0); put_u32(eblc, 6);                    // sbitOffsets

    std::vector<std::uint8_t> ebdt;
    ebdt.push_back(1); ebdt.push_back(8);  // height=1, width=8
    ebdt.push_back(0); ebdt.push_back(8);  // bearingX=0, bearingY=8
    ebdt.push_back(8);                     // advance=8
    ebdt.push_back(0x80);                  // 最左像素置位

    auto tables = base_tables();
    tables.emplace_back(tag4('E', 'B', 'L', 'C'), std::move(eblc));
    tables.emplace_back(tag4('E', 'B', 'D', 'T'), std::move(ebdt));
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    const auto glyph = face->glyph(U'A', 16.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->bitmap.width() == 8);
    CHECK(glyph->bitmap.height() == 1);
    CHECK(glyph->bitmap.at(0, 0, 3) == 255);
    CHECK(glyph->bitmap.at(1, 0, 3) == 0);
    CHECK(glyph->bitmap.at(0, 0, 0) == 255);
}

struct SvgDocSpec {
    std::uint16_t first = 1;
    std::uint16_t last = 1;
    std::string doc;
};

// 规范 SVG 表（version 0）：10 字节头（version / offsetToSVGDocIndex / reserved）+ 文档索引 + 文档。
std::vector<std::uint8_t> build_svg_table_multi(const std::vector<SvgDocSpec>& docs) {
    std::vector<std::uint8_t> svg;
    put_u16(svg, 0);   // version = 0
    put_u32(svg, 10);  // offsetToSVGDocIndex = 10
    put_u32(svg, 0);   // reserved = 0
    put_u16(svg, static_cast<std::uint16_t>(docs.size()));
    std::uint32_t off = 2 + 12 * static_cast<std::uint32_t>(docs.size());
    for (const auto& d : docs) {
        put_u16(svg, d.first);
        put_u16(svg, d.last);
        put_u32(svg, off);
        put_u32(svg, static_cast<std::uint32_t>(d.doc.size()));
        off += static_cast<std::uint32_t>(d.doc.size());
    }
    for (const auto& d : docs) svg.insert(svg.end(), d.doc.begin(), d.doc.end());
    return svg;
}

std::vector<std::uint8_t> build_svg_table(const std::string& doc) {
    return build_svg_table_multi({SvgDocSpec{1, 1, doc}});
}

std::uint32_t crc32_calc(const std::uint8_t* p, std::size_t n) {
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

// 以 deflate stored block 构造合法 gzip 流（gzip_inflate 校验 CRC32 与 ISIZE）。
std::vector<std::uint8_t> gzip_stored(const std::string& doc) {
    std::vector<std::uint8_t> out = {0x1F, 0x8B, 0x08, 0x00, 0, 0, 0, 0, 0, 0x03};
    out.push_back(0x01);  // BFINAL=1, BTYPE=00(stored)
    const std::uint16_t len = static_cast<std::uint16_t>(doc.size());
    const std::uint16_t nlen = static_cast<std::uint16_t>(~len);
    out.push_back(static_cast<std::uint8_t>(len & 0xFF));
    out.push_back(static_cast<std::uint8_t>(len >> 8));
    out.push_back(static_cast<std::uint8_t>(nlen & 0xFF));
    out.push_back(static_cast<std::uint8_t>(nlen >> 8));
    out.insert(out.end(), doc.begin(), doc.end());
    const std::uint32_t crc = crc32_calc(reinterpret_cast<const std::uint8_t*>(doc.data()), doc.size());
    const std::uint32_t isize = static_cast<std::uint32_t>(doc.size());
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFF));
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>((isize >> (8 * i)) & 0xFF));
    return out;
}

TEST_CASE("font/color: SVG 表 rect/path 子集") {
    const std::string doc =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">"
        "<rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"#ff0000\"/>"
        "</svg>";
    auto tables = base_tables();
    tables.emplace_back(tag4('S', 'V', 'G', ' '), build_svg_table(doc));
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "svg");
    const auto glyph = face->glyph(U'A', 16.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->bitmap.width() == 16);
    CHECK(glyph->bitmap.at(8, 8, 0) == 255);
    CHECK(glyph->bitmap.at(8, 8, 1) == 0);
    CHECK(glyph->bitmap.at(8, 8, 2) == 0);
    CHECK(glyph->bitmap.at(8, 8, 3) == 255);
    CHECK(glyph->bitmap.at(0, 0, 3) == 0);

    const std::string path_doc =
        "<svg viewBox=\"0 0 100 100\"><path d=\"M10 10 L90 10 L90 90 Z\" fill=\"#00ff00\"/></svg>";
    auto t2 = base_tables();
    t2.emplace_back(tag4('S', 'V', 'G', ' '), build_svg_table(path_doc));
    const auto b2 = assemble_font(std::move(t2));
    const auto f2 = FontFace::from_memory(b2.data(), b2.size());
    REQUIRE(f2.has_value());
    const auto g2 = f2->glyph(U'A', 16.0);
    REQUIRE(g2.has_value());
    bool saw_green = false;
    for (std::uint32_t y = 0; y < g2->bitmap.height(); ++y) {
        for (std::uint32_t x = 0; x < g2->bitmap.width(); ++x) {
            if (g2->bitmap.at(x, y, 3) > 0 && g2->bitmap.at(x, y, 1) == 255) saw_green = true;
        }
    }
    CHECK(saw_green);
}

TEST_CASE("font/color: SVG 超子集（script）拒绝") {
    const std::string doc =
        "<svg viewBox=\"0 0 100 100\"><script>alert(1)</script>"
        "<rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"#ff0000\"/></svg>";
    auto tables = base_tables();
    tables.emplace_back(tag4('S', 'V', 'G', ' '), build_svg_table(doc));
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    const auto glyph = face->glyph(U'A', 16.0);
    if (glyph.has_value()) {
        CHECK(glyph->bitmap.at(8, 8, 3) == 0);  // 未渲染彩色内容
    }
}

TEST_CASE("font/color: SVG 按 glyph<id> 选择字形与 gzip 文档") {
    const std::string multi =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">"
        "<g id=\"glyph1\"><rect x=\"0\" y=\"0\" width=\"100\" height=\"100\" fill=\"#ff0000\"/></g>"
        "<g id=\"glyph2\"><rect x=\"0\" y=\"0\" width=\"100\" height=\"100\" fill=\"#00ff00\"/></g>"
        "</svg>";
    auto tables = base_tables();
    tables.emplace_back(tag4('S', 'V', 'G', ' '), build_svg_table_multi({{1, 2, multi}}));
    const auto bytes = assemble_font(std::move(tables));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "svg");

    const auto a = face->glyph(U'A', 16.0);
    REQUIRE(a.has_value());
    CHECK(a->bitmap.width() == 16);
    CHECK(a->bitmap.at(8, 8, 0) == 255);
    CHECK(a->bitmap.at(8, 8, 1) == 0);

    const auto sp = face->glyph(U' ', 16.0);
    REQUIRE(sp.has_value());
    CHECK(sp->bitmap.width() == 16);
    CHECK(sp->bitmap.at(8, 8, 1) == 255);
    CHECK(sp->bitmap.at(8, 8, 0) == 0);

    const std::string doc =
        "<svg viewBox=\"0 0 100 100\">"
        "<g id=\"glyph1\"><rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"#0000ff\"/></g>"
        "</svg>";
    const auto gz = gzip_stored(doc);
    const std::string gz_str(gz.begin(), gz.end());
    auto t2 = base_tables();
    t2.emplace_back(tag4('S', 'V', 'G', ' '), build_svg_table(gz_str));
    const auto b2 = assemble_font(std::move(t2));
    const auto f2 = FontFace::from_memory(b2.data(), b2.size());
    REQUIRE(f2.has_value());
    CHECK(f2->format_name() == "svg");
    const auto g2 = f2->glyph(U'A', 16.0);
    REQUIRE(g2.has_value());
    CHECK(g2->bitmap.width() == 16);
    CHECK(g2->bitmap.at(8, 8, 2) == 255);
    CHECK(g2->bitmap.at(8, 8, 0) == 0);
}

TEST_CASE("font/color: SVG 规范布局校验拒绝畸形表") {
    using namespace termchart::font::parse::detail;
    const std::string doc =
        "<svg viewBox=\"0 0 100 100\"><rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"#ff0000\"/></svg>";
    auto make_span = [](const std::vector<std::uint8_t>& bytes) {
        SfntTable span{};
        span.data = bytes.data();
        span.length = static_cast<std::uint32_t>(bytes.size());
        return span;
    };
    const auto good = build_svg_table(doc);
    auto ok = parse_svg_table(make_span(good));
    REQUIRE(ok.has_value());
    CHECK(ok->valid);
    REQUIRE(ok->ranges.size() == 1);
    CHECK(ok->ranges[0].offset == 10u + 2u + 12u);

    auto bad_reserved = good;
    bad_reserved[9] = 1;
    auto r1 = parse_svg_table(make_span(bad_reserved));
    REQUIRE_FALSE(r1.has_value());
    CHECK(r1.error() == termchart::ErrorCode::ParseError);

    auto bad_ver = good;
    bad_ver[1] = 1;
    auto r2 = parse_svg_table(make_span(bad_ver));
    REQUIRE_FALSE(r2.has_value());
    CHECK(r2.error() == termchart::ErrorCode::Unsupported);

    auto overlap = build_svg_table_multi({{1, 2, doc}, {2, 3, doc}});
    auto r3 = parse_svg_table(make_span(overlap));
    REQUIRE_FALSE(r3.has_value());
    CHECK(r3.error() == termchart::ErrorCode::ParseError);

    auto trunc = build_svg_table(doc);
    trunc.resize(trunc.size() - 5);
    auto r4 = parse_svg_table(make_span(trunc));
    REQUIRE_FALSE(r4.has_value());
    CHECK(r4.error() == termchart::ErrorCode::ParseError);
}
