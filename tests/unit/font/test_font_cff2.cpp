// test_font_cff2.cpp —— CFF2 blend 可变轮廓端到端测试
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
using termchart::font::parse::LoadOptions;
using termchart::testing::build_font;
using termchart::testing::put_i16;
using termchart::testing::put_u16;
using termchart::testing::put_u32;

std::uint32_t tag4(char a, char b, char c, char d) {
    return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(b) << 16) |
           (static_cast<std::uint32_t>(c) << 8) | static_cast<std::uint32_t>(d);
}

void number16(std::vector<std::uint8_t>& out, std::int16_t v) {
    out.push_back(28);
    put_i16(out, v);
}

void dict_int(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(29);
    put_u32(out, v);
}

std::vector<std::uint8_t> build_fvar() {
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0); put_u16(t, 16); put_u16(t, 0);
    put_u16(t, 1); put_u16(t, 20); put_u16(t, 0); put_u16(t, 0);
    put_u32(t, tag4('w', 'g', 'h', 't'));
    put_u32(t, 100 << 16); put_u32(t, 400 << 16); put_u32(t, 900 << 16);
    put_u16(t, 0); put_u16(t, 0);
    return t;
}

std::vector<std::uint8_t> build_cff2_varstore() {
    std::vector<std::uint8_t> store;
    put_u16(store, 1); put_u32(store, 12); put_u16(store, 1); put_u32(store, 22);
    put_u16(store, 1); put_u16(store, 1);
    put_i16(store, 0); put_i16(store, 16384); put_i16(store, 16384);
    put_u16(store, 1); put_u16(store, 1); put_u16(store, 1); put_u16(store, 0);
    put_i16(store, 200);
    std::vector<std::uint8_t> out;
    put_u16(out, static_cast<std::uint16_t>(store.size()));
    out.insert(out.end(), store.begin(), store.end());
    return out;
}

std::vector<std::uint8_t> build_cff2_charstring() {
    std::vector<std::uint8_t> cs;
    // blend: [200, 100, 1] -> 200 + scalar * 100
    number16(cs, 200);
    number16(cs, 100);
    number16(cs, 1);
    cs.push_back(16);  // blend
    number16(cs, 0);
    cs.push_back(21);  // rmoveto
    const std::int16_t lines[8] = {200, 0, 0, 200, -200, 0, 0, -200};
    for (std::int16_t v : lines) number16(cs, v);
    cs.push_back(5);   // rlineto
    cs.push_back(14);  // endchar
    return cs;
}

void append_index_cff2(std::vector<std::uint8_t>& out,
                       const std::vector<std::vector<std::uint8_t>>& items) {
    put_u32(out, static_cast<std::uint32_t>(items.size()));
    if (items.empty()) return;
    out.push_back(1);  // offSize
    std::uint32_t offset = 1;
    for (const auto& item : items) {
        out.push_back(static_cast<std::uint8_t>(offset));
        offset += static_cast<std::uint32_t>(item.size());
    }
    out.push_back(static_cast<std::uint8_t>(offset));
    for (const auto& item : items) out.insert(out.end(), item.begin(), item.end());
}

std::vector<std::uint8_t> build_cff2_table() {
    std::vector<std::uint8_t> top;
    dict_int(top, 0);  // CharStrings offset patch
    top.push_back(17);
    dict_int(top, 0);  // FDArray offset patch
    top.push_back(12); top.push_back(36);
    dict_int(top, 0);  // VarStore offset patch
    top.push_back(24);

    std::vector<std::uint8_t> cff;
    cff.push_back(2); cff.push_back(0); cff.push_back(5);
    put_u16(cff, static_cast<std::uint16_t>(top.size()));
    cff.insert(cff.end(), top.begin(), top.end());
    const std::size_t globals_off = cff.size();
    append_index_cff2(cff, {});  // empty GlobalSubrINDEX

    std::vector<std::uint8_t> cs = build_cff2_charstring();
    const std::size_t cs_off = cff.size();
    append_index_cff2(cff, {{}, {cs}, {}});
    std::vector<std::uint8_t> fd_dict;
    dict_int(fd_dict, 0); dict_int(fd_dict, 0); fd_dict.push_back(18);
    const std::size_t fd_off = cff.size();
    append_index_cff2(cff, {{fd_dict}});
    const std::size_t var_off = cff.size();
    const auto var_store = build_cff2_varstore();
    cff.insert(cff.end(), var_store.begin(), var_store.end());

    auto patch = [&](std::size_t at, std::uint32_t value) {
        for (std::size_t i = 0; i < 4; ++i) cff[at + i] = static_cast<std::uint8_t>(value >> (8 * (3 - i)));
    };
    patch(5 + 1, static_cast<std::uint32_t>(cs_off));
    patch(5 + 7, static_cast<std::uint32_t>(fd_off));
    patch(5 + 14, static_cast<std::uint32_t>(var_off));
    (void)globals_off;
    return cff;
}

std::vector<std::uint8_t> build_cff2_font() {
    const auto base = build_font();
    const auto fvar = build_fvar();
    const auto cff2 = build_cff2_table();
    std::vector<std::uint8_t> out;
    put_u32(out, 0x4F54544Fu);
    const std::uint32_t n = 7;  // cmap/head/hhea/hmtx/maxp + fvar + CFF2
    put_u16(out, static_cast<std::uint16_t>(n));
    put_u16(out, 0); put_u16(out, 0); put_u16(out, 0);
    struct Entry { std::uint32_t tag; const std::vector<std::uint8_t>* data; };
    std::vector<Entry> entries;
    for (std::uint32_t i = 0; i < 7; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t t = (static_cast<std::uint32_t>(base[e]) << 24) |
                                (static_cast<std::uint32_t>(base[e + 1]) << 16) |
                                (static_cast<std::uint32_t>(base[e + 2]) << 8) | base[e + 3];
        if (t == 0x676C7966u || t == 0x6C6F6361u) continue;
        const std::uint32_t off = (static_cast<std::uint32_t>(base[e + 8]) << 24) |
                                  (static_cast<std::uint32_t>(base[e + 9]) << 16) |
                                  (static_cast<std::uint32_t>(base[e + 10]) << 8) | base[e + 11];
        const std::uint32_t len = (static_cast<std::uint32_t>(base[e + 12]) << 24) |
                                  (static_cast<std::uint32_t>(base[e + 13]) << 16) |
                                  (static_cast<std::uint32_t>(base[e + 14]) << 8) | base[e + 15];
        entries.push_back({t, new std::vector<std::uint8_t>(base.begin() + off, base.begin() + off + len)});
    }
    entries.push_back({tag4('f', 'v', 'a', 'r'), &fvar});
    entries.push_back({tag4('C', 'F', 'F', '2'), &cff2});
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.tag < b.tag; });
    std::uint32_t offset = 12 + 16 * static_cast<std::uint32_t>(entries.size());
    for (const auto& e : entries) {
        put_u32(out, e.tag); put_u32(out, 0); put_u32(out, offset);
        put_u32(out, static_cast<std::uint32_t>(e.data->size()));
        offset += (static_cast<std::uint32_t>(e.data->size()) + 3) & ~3u;
    }
    for (const auto& e : entries) {
        out.insert(out.end(), e.data->begin(), e.data->end());
        while (out.size() & 3u) out.push_back(0);
    }
    for (auto& e : entries) {
        if (e.tag != tag4('f', 'v', 'a', 'r') && e.tag != tag4('C', 'F', 'F', '2')) delete e.data;
    }
    return out;
}

std::size_t table_offset(const std::vector<std::uint8_t>& bytes, std::uint32_t tag) {
    const std::uint16_t n = static_cast<std::uint16_t>((bytes[4] << 8) | bytes[5]);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t t = (static_cast<std::uint32_t>(bytes[e]) << 24) |
                                (static_cast<std::uint32_t>(bytes[e + 1]) << 16) |
                                (static_cast<std::uint32_t>(bytes[e + 2]) << 8) | bytes[e + 3];
        if (t == tag) {
            return (static_cast<std::uint32_t>(bytes[e + 8]) << 24) |
                   (static_cast<std::uint32_t>(bytes[e + 9]) << 16) |
                   (static_cast<std::uint32_t>(bytes[e + 10]) << 8) | bytes[e + 11];
        }
    }
    return 0;
}

LoadOptions axis(double value) {
    LoadOptions options;
    options.variations.emplace_back(tag4('w', 'g', 'h', 't'), value);
    return options;
}

}  // namespace

TEST_CASE("font/cff2: blend 轮廓随可变轴变化") {
    const auto bytes = build_cff2_font();
    const auto base = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(base.has_value());
    CHECK(base->format_name() == "cff2");
    auto base_outline = base->glyph_outline(U'A', 1000.0);
    REQUIRE(base_outline.has_value());

    const auto max = FontFace::from_memory(bytes.data(), bytes.size(), axis(900.0));
    REQUIRE(max.has_value());
    CHECK(max->identity() != base->identity());
    auto max_outline = max->glyph_outline(U'A', 1000.0);
    REQUIRE(max_outline.has_value());
    double min_x = 1e9, max_x = -1e9;
    for (const auto& c : max_outline->contours) {
        for (const auto& p : c) {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
        }
    }
    CHECK(min_x == doctest::Approx(300.0));
    CHECK(max_x == doctest::Approx(500.0));
}

TEST_CASE("font/cff2: 非法 blend 操作数返回 Unsupported 而非越界") {
    auto bytes = build_cff2_font();
    const std::size_t cff2_at = table_offset(bytes, tag4('C', 'F', 'F', '2'));
    REQUIRE(cff2_at != 0);
    const std::uint32_t cs_off = (static_cast<std::uint32_t>(bytes[cff2_at + 6]) << 24) |
                                 (static_cast<std::uint32_t>(bytes[cff2_at + 7]) << 16) |
                                 (static_cast<std::uint32_t>(bytes[cff2_at + 8]) << 8) |
                                 bytes[cff2_at + 9];
    const std::size_t data_at = cff2_at + cs_off + 4 + 1 + 3;  // 3 个字形 → 4 个 offset
    bytes[data_at + 8] = 200;  // blend 的 n  operand 从 1 改成 200
    const auto face = FontFace::from_memory(bytes.data(), bytes.size(), axis(900.0));
    REQUIRE(face.has_value());  // 表结构本身合法
    const auto outline = face->glyph_outline(U'A', 1000.0);
    REQUIRE_FALSE(outline.has_value());
    CHECK(outline.error() == ErrorCode::Unsupported);
}
