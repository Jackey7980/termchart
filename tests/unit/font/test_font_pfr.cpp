// PFR0 后端测试：程序合成最小 PFR 字体（simple 轮廓 + compound 变换）。
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/font/parse/font_loader.hpp"
#include "src/font/parse/pfr_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/parse/font_backend.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::parse::FontBackend;
using termchart::font::parse::LoadOptions;
using termchart::font::parse::GlyphOutline;
using termchart::font::parse::GlyphBitmap;
using termchart::font::parse::detail::PfrBackend;
using termchart::font::parse::detail::load_font;
using Bytes = std::vector<std::uint8_t>;

void put16(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    b.push_back(static_cast<std::uint8_t>(v & 0xFF));
}
void put24(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    b.push_back(static_cast<std::uint8_t>(v & 0xFF));
}
void put8(Bytes& b, std::uint8_t v) { b.push_back(v); }
void put16s(Bytes& b, int v) { put16(b, static_cast<std::uint32_t>(v & 0xFFFF)); }

// 命令：move/line 都用 16-bit 绝对 x、y（args_format = 0x5）。
void put_move(Bytes& b, int x, int y) {
    put8(b, 0x55);
    put16s(b, x);
    put16s(b, y);
}
void put_line(Bytes& b, int x, int y) {
    put8(b, 0x15);
    put16s(b, x);
    put16s(b, y);
}

Bytes build_pfr() {
    // GPS: 'A' = 简单矩形 (100,0)-(500,700)；'B' = compound，把 'A' 平移 (+50,+100)。
    Bytes gps;
    put8(gps, 0x00);  // simple flags：无 xorus 表、无 extra items
    put_move(gps, 100, 0);
    put_line(gps, 100, 700);
    put_line(gps, 500, 700);
    put_line(gps, 500, 0);
    put_line(gps, 100, 0);
    put8(gps, 0x00);  // end glyph
    const std::uint32_t a_off = 0;
    const std::uint32_t a_size = static_cast<std::uint32_t>(gps.size());

    const std::uint32_t b_off = static_cast<std::uint32_t>(gps.size());
    put8(gps, 0x81);  // compound | 1 subglyph
    put8(gps, 0x05);  // 2 字节 x/y delta + 1 字节 size + 2 字节 offset
    put16s(gps, 50);
    put16s(gps, 100);
    put8(gps, static_cast<std::uint8_t>(a_size));
    put16(gps, a_off);
    const std::uint32_t b_size = 9;

    // aux data：family name（type 1）+ metrics（type 2）
    Bytes aux;
    {
        const char name[] = "TestPfr";
        put16(aux, 4 + 8);  // len：含自身 2 + type 2 + 7 字节名 + 1 字节 0 填充
        put16(aux, 1);
        for (int i = 0; i < 7; ++i) put8(aux, static_cast<std::uint8_t>(name[i]));
        put8(aux, 0);
    }
    {
        put16(aux, 4 + 32);
        put16(aux, 2);
        Bytes item(32, 0);
        item[10] = 0x03;
        item[11] = 0x52;  // ascent = 850
        item[12] = 0xFF;
        item[13] = 0x6A;  // descent = -150
        item[14] = 0x00;
        item[15] = 0x32;  // leading = 50
        aux.insert(aux.end(), item.begin(), item.end());
    }

    Bytes phy;
    put16(phy, 0);     // font_ref_number
    put16(phy, 1000);  // outline_resolution
    put16(phy, 1000);  // metrics_resolution
    put16s(phy, 0);
    put16s(phy, -200);
    put16s(phy, 1000);
    put16s(phy, 800);  // bbox
    put8(phy, 0x04);   // proportional（每字符带 advance）
    put24(phy, static_cast<std::uint32_t>(aux.size()));
    phy.insert(phy.end(), aux.begin(), aux.end());
    put8(phy, 0);  // blue values count
    put8(phy, 0);  // blue_fuzz
    put8(phy, 0);  // blue_scale
    put16(phy, 0);  // vertical.standard
    put16(phy, 0);  // horizontal.standard
    put16(phy, 2);  // num_chars
    // 字符项：char_code(1) + advance(2) + gps_size(1) + gps_offset(2)
    put8(phy, 'A');
    put16s(phy, 500);
    put8(phy, static_cast<std::uint8_t>(a_size));
    put16(phy, a_off);
    put8(phy, 'B');
    put16s(phy, 600);
    put8(phy, b_size);
    put16(phy, b_off);

    const std::uint32_t hdr_size = 58;
    const std::uint32_t log_dir_off = hdr_size;
    const std::uint32_t log_dir_size = 7;
    const std::uint32_t log_font_off = log_dir_off + log_dir_size;
    const std::uint32_t log_font_size = 18;
    const std::uint32_t phy_off = log_font_off + log_font_size;
    const std::uint32_t gps_off = phy_off + static_cast<std::uint32_t>(phy.size());

    Bytes out;
    out.reserve(gps_off + gps.size());
    out.insert(out.end(), {'P', 'F', 'R', '0'});
    put16(out, 1);       // version
    put16(out, 0x0D0A);  // CR/LF
    put16(out, hdr_size);
    put16(out, log_dir_size);
    put16(out, log_dir_off);
    put16(out, log_font_size);  // log_font_max_size
    put24(out, log_font_size);
    put24(out, log_font_off);
    put16(out, static_cast<std::uint32_t>(phy.size()));  // phy_font_max_size
    put24(out, static_cast<std::uint32_t>(phy.size()));
    put24(out, phy_off);
    put16(out, static_cast<std::uint32_t>(gps.size()));  // gps_max_size
    put24(out, static_cast<std::uint32_t>(gps.size()));
    put24(out, gps_off);
    put8(out, 0);  // max_blue_values
    put8(out, 0);  // max_x_orus
    put8(out, 0);  // max_y_orus
    while (out.size() < 52) put8(out, 0);
    put16(out, 1);  // num_phy_fonts
    while (out.size() < hdr_size) put8(out, 0);

    // logical font 目录：num_fonts(2) + [size(2), offset(3)]
    put16(out, 1);
    put16(out, log_font_size);
    put24(out, log_font_off);

    // logical font 记录：12 字节矩阵 + flags + phys_size(2) + phys_offset(3)
    for (int i = 0; i < 12; ++i) put8(out, 0);
    put8(out, 0);
    put16(out, static_cast<std::uint32_t>(phy.size()));
    put24(out, phy_off);

    out.insert(out.end(), phy.begin(), phy.end());
    out.insert(out.end(), gps.begin(), gps.end());
    return out;
}

}  // namespace

TEST_CASE("PFR0 后端：解析 basic 字体与字形") {
    const Bytes bytes = build_pfr();
    PfrBackend be(bytes.data(), bytes.size());
    REQUIRE(be.valid());
    REQUIRE(be.last_error() == ErrorCode::Ok);
    CHECK(be.format_name() == "pfr");
    CHECK(be.family_name() == "TestPfr");
    CHECK(be.units_per_em() == doctest::Approx(1000.0));
    CHECK(be.glyph_count() == 3);
    CHECK(be.glyph_index('A') == 1);
    CHECK(be.glyph_index('B') == 2);
    CHECK(be.glyph_index('C') == 0);
    CHECK(be.advance_units(1) == 500);
    CHECK(be.advance_units(2) == 600);
    CHECK(be.advance_units(0) == 0);

    const auto m = be.metrics(1000.0);
    CHECK(m.ascent == doctest::Approx(850.0));
    CHECK(m.descent == doctest::Approx(-150.0));
    CHECK(m.line_gap == doctest::Approx(50.0));
    CHECK(be.metrics(100.0).ascent == doctest::Approx(85.0));
}

TEST_CASE("PFR0 后端：简单轮廓与 y 轴翻转") {
    const Bytes bytes = build_pfr();
    PfrBackend be(bytes.data(), bytes.size());
    REQUIRE(be.valid());
    auto out = be.glyph_outline('A', 1000.0);
    REQUIRE(out.has_value());
    const GlyphOutline& o = *out;
    CHECK(o.advance_x == doctest::Approx(500.0));
    REQUIRE(o.contours.size() == 1);
    REQUIRE(o.contours[0].size() == 4);
    CHECK(o.contours[0][0].x == doctest::Approx(100.0));
    CHECK(o.contours[0][0].y == doctest::Approx(0.0));
    CHECK(o.contours[0][1].x == doctest::Approx(100.0));
    CHECK(o.contours[0][1].y == doctest::Approx(-700.0));
    CHECK(o.contours[0][2].x == doctest::Approx(500.0));
    CHECK(o.contours[0][2].y == doctest::Approx(-700.0));
    CHECK(o.contours[0][3].x == doctest::Approx(500.0));
    CHECK(o.contours[0][3].y == doctest::Approx(0.0));
}

TEST_CASE("PFR0 后端：compound 平移组合") {
    const Bytes bytes = build_pfr();
    PfrBackend be(bytes.data(), bytes.size());
    REQUIRE(be.valid());
    auto out = be.glyph_outline('B', 1000.0);
    REQUIRE(out.has_value());
    const GlyphOutline& o = *out;
    CHECK(o.advance_x == doctest::Approx(600.0));
    REQUIRE(o.contours.size() == 1);
    REQUIRE(o.contours[0].size() == 4);
    CHECK(o.contours[0][0].x == doctest::Approx(150.0));
    CHECK(o.contours[0][0].y == doctest::Approx(-100.0));
    CHECK(o.contours[0][2].x == doctest::Approx(550.0));
    CHECK(o.contours[0][2].y == doctest::Approx(-800.0));
}

TEST_CASE("PFR0 后端：位图输出") {
    const Bytes bytes = build_pfr();
    PfrBackend be(bytes.data(), bytes.size());
    REQUIRE(be.valid());
    auto g = be.glyph('A', 100.0);
    REQUIRE(g.has_value());
    const GlyphBitmap& bm = *g;
    CHECK(bm.advance_x == doctest::Approx(50.0));
    CHECK(!bm.bitmap.empty());
}

TEST_CASE("PFR0 后端：错误语义与 load_font 分发") {
    const Bytes bytes = build_pfr();
    {
        PfrBackend bad(bytes.data(), 4);
        CHECK(!bad.valid());
        CHECK(bad.last_error() == ErrorCode::ParseError);
        auto g = bad.glyph('A', 12.0);
        CHECK(!g.has_value());
        CHECK(g.error() == ErrorCode::Unsupported);
    }
    {
        Bytes v5 = bytes;
        v5[5] = 5;
        PfrBackend bad(v5.data(), v5.size());
        CHECK(!bad.valid());
        CHECK(bad.last_error() == ErrorCode::Unsupported);
    }
    {
        Bytes trunc = bytes;
        trunc.resize(bytes.size() - 3);
        PfrBackend bad(trunc.data(), trunc.size());
        CHECK(!bad.valid());
    }
    {
        PfrBackend be(bytes.data(), bytes.size());
        REQUIRE(be.valid());
        auto bad = be.glyph_id(99, 12.0);
        CHECK(!bad.has_value());
        CHECK(bad.error() == ErrorCode::OutOfRange);
    }
    {
        auto loaded = load_font(bytes.data(), bytes.size(), LoadOptions{});
        REQUIRE(loaded.has_value());
        const FontBackend& be = *loaded.value().backend;
        CHECK(be.valid());
        CHECK(be.format_name() == "pfr");
        CHECK(be.units_per_em() == doctest::Approx(1000.0));
        CHECK(be.glyph_index('A') == 1);
    }
}
