// test_glyph_synthesis.cpp —— §17.25 字形合成目录与 8×8 几何位图（P3.3）
//
// 三道验收（§17.30 反偷懒）：
//   1. 1,088 码位逐块可数（128+32+256+128+112+256+176），缺一即 fail；
//   2. 416 个就绪码位（Braille 256 + Block 32 + Box Drawing 128）8×8 几何
//      逐点手算对拍 + 与 tests/golden/glyph_synthesis_8x8.txt 逐字节一致；
//   3. 其余 672 码位目录齐、bits=0（pending，不虚报 IoU ≥0.90——R-D5）。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "termchart/style/glyph_synthesis.hpp"

namespace {

using namespace termchart::style;

bool bit_at(std::uint64_t bits, int x, int y) {
    return ((bits >> (63 - (y * 8 + x))) & 1ull) != 0;
}

std::uint64_t rect(int x0, int y0, int x1, int y1) {
    std::uint64_t b = 0;
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) b |= (1ull << (63 - (y * 8 + x)));
    }
    return b;
}

}  // namespace

TEST_CASE("glyph/slots: 1088 码位逐块可数、递增唯一、无未分配（§17.30）") {
    CHECK(kGlyphSlotCount == 1088);
    CHECK(kGlyphAssignedCount == 1088);
    CHECK(kGlyphRasterReadyCount == 416);
    const std::array<std::pair<std::uint32_t, std::size_t>, 9> blocks{{
        {0x2190, 112}, {0x2200, 256}, {0x2500, 128}, {0x2580, 32}, {0x25A0, 96},
        {0x27C0, 48}, {0x2800, 256}, {0x2980, 128}, {0x1F780, 32},
    }};
    std::size_t idx = 0;
    for (const auto& [lo, n] : blocks) {
        for (std::size_t i = 0; i < n; ++i) {
            REQUIRE(idx < kGlyphSlotCount);
            CHECK(kGlyphSlots[idx].cp == lo + i);
            CHECK(kGlyphSlots[idx].assigned);
            ++idx;
        }
    }
    CHECK(idx == kGlyphSlotCount);
    for (std::size_t i = 1; i < kGlyphSlotCount; ++i) {
        CHECK(kGlyphSlots[i].cp > kGlyphSlots[i - 1].cp);
    }
    CHECK(find_glyph_slot(0x2190) == &kGlyphSlots[0]);
    CHECK(find_glyph_slot(0x2500) == &kGlyphSlots[368]);
    CHECK(find_glyph_slot(0x29FF) == &kGlyphSlots[1055]);
    CHECK(find_glyph_slot(0x1F79F) == &kGlyphSlots[1087]);
    CHECK(find_glyph_slot(0x0041) == nullptr);  // 非 7 区块（拉丁 A）
    CHECK(find_glyph_slot(0x2600) == nullptr);  // Misc Symbols 不属本轴
}

TEST_CASE("glyph/braille: 256 点阵逐点几何（2×4 点位 × 2×2 像素）") {
    // U+2800 空点阵（全 0，合法位图）
    CHECK(glyph_bits_8x8(0x2800) == 0);
    // dot1=(col0,row0) → x=1..2,y=0..1
    CHECK(glyph_bits_8x8(0x2801) == rect(1, 0, 3, 2));
    // dot2=(col0,row1) → x=1..2,y=2..3
    CHECK(glyph_bits_8x8(0x2802) == rect(1, 2, 3, 4));
    // dot4=(col1,row0) → x=5..6,y=0..1
    CHECK(glyph_bits_8x8(0x2808) == rect(5, 0, 7, 2));
    // dot7=(col0,row3) → x=1..2,y=6..7
    CHECK(glyph_bits_8x8(0x2840) == rect(1, 6, 3, 8));
    // dot8=(col1,row3) → x=5..6,y=6..7
    CHECK(glyph_bits_8x8(0x2880) == rect(5, 6, 7, 8));
    // U+28FF 全部 8 点
    const std::uint64_t all = glyph_bits_8x8(0x28FF);
    CHECK(all == (rect(1, 0, 3, 2) | rect(1, 2, 3, 4) | rect(1, 4, 3, 6) | rect(1, 6, 3, 8) |
                  rect(5, 0, 7, 2) | rect(5, 2, 7, 4) | rect(5, 4, 7, 6) | rect(5, 6, 7, 8)));
    // 每个点的 2×2 像素全黑，点外全白
    CHECK(bit_at(all, 1, 0));
    CHECK(bit_at(all, 2, 1));
    CHECK(bit_at(all, 5, 7));
    CHECK_FALSE(bit_at(all, 0, 0));
    CHECK_FALSE(bit_at(all, 3, 3));
    CHECK_FALSE(bit_at(all, 4, 4));
}

TEST_CASE("glyph/block: 32 分数块几何（半块/八分块/四象限/全块）") {
    CHECK(glyph_bits_8x8(0x2588) == rect(0, 0, 8, 8));  // FULL BLOCK
    CHECK(glyph_bits_8x8(0x2580) == rect(0, 0, 8, 4));  // UPPER HALF
    CHECK(glyph_bits_8x8(0x2584) == rect(0, 4, 8, 8));  // LOWER HALF
    CHECK(glyph_bits_8x8(0x258C) == rect(0, 0, 4, 8));  // LEFT HALF
    CHECK(glyph_bits_8x8(0x2590) == rect(4, 0, 8, 8));  // RIGHT HALF
    CHECK(glyph_bits_8x8(0x2581) == rect(0, 7, 8, 8));  // LOWER ONE EIGHTH
    CHECK(glyph_bits_8x8(0x2587) == rect(0, 1, 8, 8));  // LOWER SEVEN EIGHTHS
    CHECK(glyph_bits_8x8(0x2599) == (rect(0, 0, 4, 4) | rect(0, 4, 4, 8) | rect(4, 4, 8, 8)));  // 三象限组合
    CHECK(glyph_bits_8x8(0x2596) == rect(0, 4, 4, 8));  // QUADRANT LOWER LEFT
    CHECK(glyph_bits_8x8(0x259F) == (rect(4, 0, 8, 4) | rect(0, 4, 8, 8)));  // 右上 + 下全
}

TEST_CASE("glyph/box: 128 连线几何（轻/重/双线 × 四方）") {
    CHECK(glyph_bits_8x8(0x2500) == rect(0, 3, 8, 4));  // LIGHT HORIZONTAL
    CHECK(glyph_bits_8x8(0x2502) == rect(3, 0, 4, 8));  // LIGHT VERTICAL
    CHECK(glyph_bits_8x8(0x250C) == (rect(3, 3, 8, 4) | rect(3, 3, 4, 8)));  // DOWN AND RIGHT
    CHECK(glyph_bits_8x8(0x2510) == (rect(0, 3, 4, 4) | rect(3, 3, 4, 8)));  // DOWN AND LEFT
    CHECK(glyph_bits_8x8(0x2514) == (rect(3, 3, 8, 4) | rect(3, 0, 4, 4)));  // UP AND RIGHT
    CHECK(glyph_bits_8x8(0x2518) == (rect(0, 3, 4, 4) | rect(3, 0, 4, 4)));  // UP AND LEFT
    CHECK(glyph_bits_8x8(0x2550) == (rect(0, 2, 8, 3) | rect(0, 4, 8, 5)));  // DOUBLE HORIZONTAL
    CHECK(glyph_bits_8x8(0x2551) == (rect(2, 0, 3, 8) | rect(4, 0, 5, 8)));  // DOUBLE VERTICAL
    CHECK(glyph_bits_8x8(0x2501) == rect(0, 3, 8, 5));  // HEAVY HORIZONTAL（2 像素粗）
}

TEST_CASE("glyph/pending: 其余 672 码位目录齐、位图待合成（不虚报 IoU）") {
    std::size_t ready = 0, pending = 0;
    for (const GlyphSlot& s : kGlyphSlots) {
        const bool is_ready = (s.family == GlyphFamily::BoxDrawing ||
                               s.family == GlyphFamily::Block ||
                               s.family == GlyphFamily::Braille);
        if (is_ready) {
            ++ready;
            if (s.cp != 0x2800) CHECK(s.bits != 0);  // 除空盲文点阵外，就绪码位必有非零位图
        } else {
            ++pending;
            CHECK(s.bits == 0);
        }
    }
    CHECK(ready == 416);
    CHECK(pending == 672);
}

TEST_CASE("glyph/golden: 416 个就绪码位与 golden 快照逐字节一致") {
    std::ifstream f(std::string("tests/golden/glyph_synthesis_8x8.txt"));
    if (!f.is_open()) f.open(std::string("../../tests/golden/glyph_synthesis_8x8.txt"));    // cwd=build/ninja
    if (!f.is_open()) f.open(std::string("../../../tests/golden/glyph_synthesis_8x8.txt"));  // cwd=build/ninja/tests
    REQUIRE(f.is_open());
    std::string line;
    std::size_t n = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto colon = line.find(':');
        REQUIRE(colon != std::string::npos);
        const std::uint32_t cp = static_cast<std::uint32_t>(std::stoul(line.substr(2, colon - 2), nullptr, 16));
        const std::uint64_t expected = std::stoull(line.substr(colon + 1), nullptr, 16);
        CHECK(glyph_bits_8x8(cp) == expected);
        ++n;
    }
    CHECK(n == 416);
}
