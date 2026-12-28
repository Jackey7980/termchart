// test_font_variable.cpp —— fvar/avar/gvar/HVAR 可变字体端到端测试
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "src/font/parse/variation_font.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::LoadOptions;
using termchart::testing::build_font;
using termchart::testing::put_i16;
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

std::vector<std::uint8_t> build_fvar() {
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0);          // major / minor
    put_u16(t, 16); put_u16(t, 0);         // axesOffset / reserved
    put_u16(t, 1); put_u16(t, 20);         // axisCount / axisSize
    put_u16(t, 0); put_u16(t, 0);          // instanceCount / instanceSize
    put_u32(t, tag4('w', 'g', 'h', 't'));  // axisTag
    put_u32(t, 100 << 16);                 // min 100
    put_u32(t, 400 << 16);                 // default 400
    put_u32(t, 900 << 16);                 // max 900
    put_u16(t, 0); put_u16(t, 0);          // flags / nameID
    return t;
}

std::vector<std::uint8_t> build_avar() {
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0); put_u16(t, 0);  // major/minor/reserved
    put_u16(t, 1);                               // axisCount
    put_u16(t, 3);                               // positionMapCount
    put_i16(t, -16384); put_i16(t, -16384);
    put_i16(t, 0); put_i16(t, 0);
    put_i16(t, 16384); put_i16(t, 16384);
    return t;
}

std::vector<std::uint8_t> build_gvar() {
    // 共享点号 + 两个 tuple：第二个 tuple 全零，专门锁定"游标被 delta 解析
    // 前移后又被重复计入 tuple 起点"的回归（真实 Cascadia/Bahnschrift 触发）。
    std::vector<std::uint8_t> serial;
    serial.push_back(4);        // shared point count = 4
    serial.push_back(0x03);     // one run of 4 uint8 point deltas
    serial.push_back(0); serial.push_back(1); serial.push_back(1); serial.push_back(1);
    serial.push_back(0x43);     // 4 int16 X deltas
    for (int i = 0; i < 4; ++i) put_i16(serial, i < 2 ? 100 : 0);
    serial.push_back(0x43);     // 4 int16 Y deltas
    for (int i = 0; i < 4; ++i) put_i16(serial, 0);
    serial.push_back(0x83);     // tuple1: 4 zero X deltas
    serial.push_back(0x83);     // tuple1: 4 zero Y deltas

    std::vector<std::uint8_t> glyph;
    put_u16(glyph, 0x8002);                  // SHARED_POINT_NUMBERS + 2 tuples
    put_u16(glyph, 16);                      // dataOffset = 4 + 2 * header(6)
    put_u16(glyph, 18); put_u16(glyph, 0x8000); put_i16(glyph, 16384);
    put_u16(glyph, 2);  put_u16(glyph, 0x8000); put_i16(glyph, 16384);
    glyph.insert(glyph.end(), serial.begin(), serial.end());

    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0);
    put_u16(t, 1); put_u16(t, 0);            // axisCount / sharedTupleCount
    put_u32(t, 0);                           // sharedTuplesOffset
    put_u16(t, 3); put_u16(t, 0);            // glyphCount / short offsets
    put_u32(t, 28);                          // glyphVariationDataArrayOffset
    put_u16(t, 0); put_u16(t, 0);
    put_u16(t, static_cast<std::uint16_t>(glyph.size() / 2));
    put_u16(t, static_cast<std::uint16_t>(glyph.size() / 2));
    t.insert(t.end(), glyph.begin(), glyph.end());
    return t;
}

std::vector<std::uint8_t> build_hvar() {
    std::vector<std::uint8_t> store;
    put_u16(store, 1); put_u32(store, 12); put_u16(store, 1); put_u32(store, 22);
    // VariationRegionList @12
    put_u16(store, 1); put_u16(store, 1);
    put_i16(store, 0); put_i16(store, 16384); put_i16(store, 16384);
    // ItemVariationData @22
    put_u16(store, 1); put_u16(store, 1); put_u16(store, 1); put_u16(store, 0);
    put_i16(store, 200);

    const std::uint32_t map_off = 12 + static_cast<std::uint32_t>(store.size());
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0); put_u32(t, 12); put_u32(t, map_off);
    t.insert(t.end(), store.begin(), store.end());
    t.push_back(0);                // DeltaSetIndexMap format 0
    t.push_back(0);                // entryFormat: innerBits=1, entrySize=1
    put_u16(t, 3);                 // mapCount
    t.push_back(0); t.push_back(0); t.push_back(0);
    return t;
}

std::vector<std::uint8_t> build_variable_font() {
    const auto base = build_font();
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e), std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len));
    }
    tables.emplace_back(tag4('f', 'v', 'a', 'r'), build_fvar());
    tables.emplace_back(tag4('a', 'v', 'a', 'r'), build_avar());
    tables.emplace_back(tag4('g', 'v', 'a', 'r'), build_gvar());
    tables.emplace_back(tag4('H', 'V', 'A', 'R'), build_hvar());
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

void patch_u32(std::vector<std::uint8_t>& bytes, std::size_t at, std::uint32_t value) {
    bytes[at] = static_cast<std::uint8_t>(value >> 24);
    bytes[at + 1] = static_cast<std::uint8_t>(value >> 16);
    bytes[at + 2] = static_cast<std::uint8_t>(value >> 8);
    bytes[at + 3] = static_cast<std::uint8_t>(value);
}

std::size_t table_offset(const std::vector<std::uint8_t>& bytes, std::uint32_t tag) {
    const std::uint16_t n = rd16(bytes, 4);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        if (rd32(bytes, e) == tag) return rd32(bytes, e + 8);
    }
    return 0;
}

LoadOptions axis(double value) {
    LoadOptions options;
    options.variations.emplace_back(tag4('w', 'g', 'h', 't'), value);
    return options;
}

}  // namespace

TEST_CASE("font/var: 可变字体默认实例与 glyf/HVAR 增量") {
    const auto bytes = build_variable_font();
    const auto base = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(base.has_value());
    CHECK(base->advance_units(1) == 600);
    auto base_outline = base->glyph_outline(U'A', 1000.0);
    REQUIRE(base_outline.has_value());
    CHECK(base_outline->advance_x == doctest::Approx(600.0));

    const auto max = FontFace::from_memory(bytes.data(), bytes.size(), axis(900.0));
    REQUIRE(max.has_value());
    CHECK(max->identity() != base->identity());
    CHECK(max->advance_units(1) == 800);
    auto max_outline = max->glyph_outline(U'A', 1000.0);
    REQUIRE(max_outline.has_value());
    CHECK(max_outline->advance_x == doctest::Approx(800.0));
    double min_x = 1e9, max_x = -1e9;
    for (const auto& contour : max_outline->contours) {
        for (const auto& p : contour) {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
        }
    }
    CHECK(min_x == doctest::Approx(200.0));
    CHECK(max_x == doctest::Approx(500.0));
}

TEST_CASE("font/var: 中间实例、轴钳制与未知轴负测") {
    const auto bytes = build_variable_font();
    const auto mid = FontFace::from_memory(bytes.data(), bytes.size(), axis(650.0));
    REQUIRE(mid.has_value());
    CHECK(mid->advance_units(1) == 700);
    const auto clamped = FontFace::from_memory(bytes.data(), bytes.size(), axis(1000.0));
    REQUIRE(clamped.has_value());
    CHECK(clamped->advance_units(1) == 800);

    LoadOptions bad;
    bad.variations.emplace_back(tag4('b', 'a', 'd', '!'), 1.0);
    const auto failed = FontFace::from_memory(bytes.data(), bytes.size(), bad);
    REQUIRE_FALSE(failed.has_value());
    CHECK(failed.error() == ErrorCode::InvalidArgument);

    auto broken = build_variable_font();
    const std::size_t fvar_at = table_offset(broken, tag4('f', 'v', 'a', 'r'));
    REQUIRE(fvar_at != 0);
    patch_u32(broken, fvar_at + 16 + 8, 1000u << 16);  // default > max
    const auto bad_axis = FontFace::from_memory(broken.data(), broken.size());
    REQUIRE_FALSE(bad_axis.has_value());
    CHECK(bad_axis.error() == ErrorCode::ParseError);
}

TEST_CASE("font/var: 多轴 region scalar 与跨 0 非对称 region") {
    using termchart::font::parse::detail::ItemVariationStore;
    using termchart::font::parse::detail::region_scalar;
    const auto put_f2dot14 = [](std::vector<std::uint8_t>& v, double x) {
        put_i16(v, static_cast<std::int16_t>(x * 16384.0 + 0.5));
    };

    // 跨 0 非对称 region：start=-1, peak=0.5, end=1，coord=0.75 → (1-0.75)/(1-0.5)=0.5
    CHECK(region_scalar({0.75}, {-1.0, 0.5, 1.0}) == doctest::Approx(0.5));
    CHECK(region_scalar({-0.5}, {-1.0, 0.5, 1.0}) == doctest::Approx(1.0 / 3.0));

    std::vector<std::uint8_t> s;
    put_u16(s, 1); put_u32(s, 12); put_u16(s, 1);  // header: format / regionListOff / dataCount
    put_u32(s, 28);                                // itemVariationDataOffsets[0]
    put_u16(s, 2); put_u16(s, 1);                  // VariationRegionList: 2 axes, 1 region
    put_f2dot14(s, 0); put_f2dot14(s, 0.5); put_f2dot14(s, 1);
    put_f2dot14(s, 0); put_f2dot14(s, 0.5); put_f2dot14(s, 1);
    put_u16(s, 1); put_u16(s, 1); put_u16(s, 1);  // itemCount/wordCount/regionIndexCount
    put_u16(s, 0); put_i16(s, 120);               // regionIndex / delta

    std::size_t consumed = 0;
    auto store = ItemVariationStore::parse(s.data(), s.size(), consumed);
    REQUIRE(store.has_value());
    double value = -1.0;
    REQUIRE(store->accumulate(0, 0, {0.5, 0.25}, value));
    // 两轴 scalar 连乘：1.0 * 0.5 = 0.5，delta=120 → 60
    CHECK(value == doctest::Approx(60.0));
    std::vector<double> scalars;
    REQUIRE(store->scalars(0, {0.5, 0.25}, scalars));
    REQUIRE(scalars.size() == 1);
    CHECK(scalars[0] == doctest::Approx(0.5));
}
