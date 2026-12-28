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

void put_offset(std::vector<std::uint8_t>& out, std::uint32_t value, std::uint8_t bytes) {
    for (int shift = static_cast<int>(bytes) - 1; shift >= 0; --shift) {
        out.push_back(static_cast<std::uint8_t>(value >> (8 * shift)));
    }
}

std::vector<std::uint8_t> build_cff_table(
    std::vector<std::uint8_t> charstring = {},
    const std::vector<std::vector<std::uint8_t>>& global_subrs = {}) {
    std::vector<std::uint8_t> global_index;
    if (global_subrs.empty()) {
        put_u16(global_index, 0);
    } else {
        std::uint32_t total = 1;
        for (const auto& subr : global_subrs) {
            total += static_cast<std::uint32_t>(subr.size());
        }
        const std::uint8_t os = total <= 0xFFu ? 1 : (total <= 0xFFFFu ? 2 : 4);
        put_u16(global_index, static_cast<std::uint16_t>(global_subrs.size()));
        global_index.push_back(os);
        std::uint32_t off = 1;
        put_offset(global_index, off, os);
        for (const auto& subr : global_subrs) {
            off += static_cast<std::uint32_t>(subr.size());
            put_offset(global_index, off, os);
        }
        for (const auto& subr : global_subrs) {
            global_index.insert(global_index.end(), subr.begin(), subr.end());
        }
    }
    const std::uint32_t charstrings_off = 29 + static_cast<std::uint32_t>(global_index.size());
    std::vector<std::uint8_t> top;
    number(top, static_cast<std::int32_t>(charstrings_off));
    top.push_back(17);  // CharStrings operator

    if (charstring.empty()) {
        number(charstring, 200); number(charstring, 0); charstring.push_back(21);  // rmoveto
        const std::int32_t lines[8] = {200, 0, 0, 200, -200, 0, 0, -200};
        for (std::int32_t v : lines) number(charstring, v);
        charstring.push_back(5);   // rlineto
        charstring.push_back(14);  // endchar
    }

    std::vector<std::uint8_t> cff;
    cff.push_back(1); cff.push_back(0); cff.push_back(4); cff.push_back(1);  // header
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1); cff.push_back(5);
    const char name[] = "Test";
    cff.insert(cff.end(), name, name + 4);  // Name INDEX
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + top.size()));
    cff.insert(cff.end(), top.begin(), top.end());  // Top DICT INDEX
    put_u16(cff, 0);  // String INDEX（空）
    cff.insert(cff.end(), global_index.begin(), global_index.end());  // Global Subr INDEX
    cff.resize(charstrings_off, 0);
    const std::uint32_t cs_end = 1 + static_cast<std::uint32_t>(charstring.size());
    const std::uint8_t off_size = cs_end <= 0xFFu ? 1 : (cs_end <= 0xFFFFu ? 2 : 4);
    put_u16(cff, 3); cff.push_back(off_size);  // 3 个字形：.notdef / A / space
    put_offset(cff, 1, off_size);
    put_offset(cff, 1, off_size);
    put_offset(cff, cs_end, off_size);
    put_offset(cff, cs_end, off_size);
    cff.insert(cff.end(), charstring.begin(), charstring.end());
    return cff;
}

std::vector<std::uint8_t> build_cff_font_from_table(std::vector<std::uint8_t> cff_table) {
    const auto ttf = build_font();
    const std::uint16_t n = rd16(ttf, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t tag = rd32(ttf, e);
        if (tag == 0x676C7966u /* glyf */ || tag == 0x6C6F6361u /* loca */) continue;
        const std::uint32_t off = rd32(ttf, e + 8);
        const std::uint32_t len = rd32(ttf, e + 12);
        tables.emplace_back(tag, std::vector<std::uint8_t>(ttf.begin() + off, ttf.begin() + off + len));
    }
    tables.emplace_back(0x43464620u /* CFF  */, std::move(cff_table));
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

std::vector<std::uint8_t> build_cff_font(
    std::vector<std::uint8_t> charstring = {},
    const std::vector<std::vector<std::uint8_t>>& global_subrs = {}) {
    return build_cff_font_from_table(build_cff_table(std::move(charstring), global_subrs));
}

void patch32(std::vector<std::uint8_t>& bytes, std::size_t pos, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[pos + static_cast<std::size_t>(i)] =
            static_cast<std::uint8_t>(value >> (8 * (3 - i)));
    }
}

std::vector<std::uint8_t> build_cid_cff_table(bool fdselect3) {
    std::vector<std::uint8_t> top;
    number(top, 0); number(top, 0); number(top, 0);  // ROS: Adobe / Identity / 0
    top.push_back(12); top.push_back(30);  // ROS = 12 30，不是 12 3
    number(top, 0); const std::size_t cs_pos = top.size() - 4; top.push_back(17);
    number(top, 0); const std::size_t fd_pos = top.size() - 4; top.push_back(12); top.push_back(36);
    number(top, 0); const std::size_t sel_pos = top.size() - 4; top.push_back(12); top.push_back(37);

    std::vector<std::uint8_t> fd;
    number(fd, 0); const std::size_t priv_size_pos = fd.size() - 4;
    number(fd, 0); const std::size_t priv_off_pos = fd.size() - 4;
    fd.push_back(18);  // Private [size, offset]

    std::vector<std::uint8_t> charstring;
    number(charstring, 200); number(charstring, 0); charstring.push_back(21);
    const std::int32_t lines[8] = {200, 0, 0, 200, -200, 0, 0, -200};
    for (std::int32_t v : lines) number(charstring, v);
    charstring.push_back(5);
    charstring.push_back(14);

    std::vector<std::uint8_t> cff;
    cff.push_back(1); cff.push_back(0); cff.push_back(4); cff.push_back(1);
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1); cff.push_back(4);
    const char name[] = "CID";
    cff.insert(cff.end(), name, name + 3);
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + top.size()));
    const std::size_t top_start = cff.size();
    cff.insert(cff.end(), top.begin(), top.end());
    put_u16(cff, 0);  // String INDEX
    put_u16(cff, 0);  // Global Subr INDEX

    const std::uint32_t fd_off = static_cast<std::uint32_t>(cff.size());
    put_u16(cff, 1); cff.push_back(1); cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + fd.size()));
    const std::size_t fd_start = cff.size();
    cff.insert(cff.end(), fd.begin(), fd.end());

    const std::uint32_t sel_off = static_cast<std::uint32_t>(cff.size());
    if (fdselect3) {
        cff.push_back(3);          // format 3
        put_u16(cff, 1);           // 1 range
        put_u16(cff, 0); cff.push_back(0);  // first=0 (uint16), fd=0
        put_u16(cff, 3);           // sentinel = numGlyphs
    } else {
        cff.push_back(0);          // format 0
        cff.insert(cff.end(), {0, 0, 0});
    }

    const std::uint32_t cs_off = static_cast<std::uint32_t>(cff.size());
    const std::uint32_t cs_end = 1 + static_cast<std::uint32_t>(charstring.size());
    put_u16(cff, 3); cff.push_back(1);
    put_offset(cff, 1, 1); put_offset(cff, 1, 1);
    put_offset(cff, cs_end, 1); put_offset(cff, cs_end, 1);
    cff.insert(cff.end(), charstring.begin(), charstring.end());

    const std::uint32_t priv_off = static_cast<std::uint32_t>(cff.size());
    patch32(cff, top_start + cs_pos, cs_off);
    patch32(cff, top_start + fd_pos, fd_off);
    patch32(cff, top_start + sel_pos, sel_off);
    patch32(cff, fd_start + priv_size_pos, 0);
    patch32(cff, fd_start + priv_off_pos, priv_off);
    return cff;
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

TEST_CASE("font/cff: 恶意 CharString 被拒绝而不是越界/死循环") {
    const auto expect_unsupported = [](std::vector<std::uint8_t> cs,
                                       std::vector<std::vector<std::uint8_t>> subrs = {}) {
        const auto bytes = build_cff_font(std::move(cs), subrs);
        const auto face = FontFace::from_memory(bytes.data(), bytes.size());
        REQUIRE(face.has_value());
        const auto outline = face->glyph_outline(U'A', 16.0);
        REQUIRE_FALSE(outline.has_value());
        CHECK(outline.error() == termchart::ErrorCode::Unsupported);
    };

    std::vector<std::uint8_t> stack_overflow(49, 139);  // 49 个 0 > 规范上限 48
    stack_overflow.push_back(14);
    expect_unsupported(stack_overflow);

    std::vector<std::uint8_t> step_budget;              // 12 万条指令 > 10 万上限
    for (int i = 0; i < 40000; ++i) {
        step_budget.push_back(139);
        step_budget.push_back(139);
        step_budget.push_back(1);  // hstem（消耗两个操作数）
    }
    step_budget.push_back(14);
    expect_unsupported(step_budget);

    const std::vector<std::uint8_t> hintmask_overrun{139, 139, 1, 19};  // 声明 1 stem，无 mask 字节
    expect_unsupported(hintmask_overrun);

    std::vector<std::uint8_t> recursive_subr;           // 全局 subr 0 递归调用自身
    number(recursive_subr, -107);                       // bias(1) = 107 → 索引 0
    recursive_subr.push_back(29);                       // callgsubr
    recursive_subr.push_back(11);                       // return
    std::vector<std::uint8_t> recursive_glyph;
    number(recursive_glyph, -107);
    recursive_glyph.push_back(29);
    recursive_glyph.push_back(14);
    expect_unsupported(recursive_glyph, {recursive_subr});
}

TEST_CASE("font/cff: CID-keyed CFF 通过 ROS/FDArray/FDSelect 产出字形") {
    const auto bytes = build_cff_font_from_table(build_cid_cff_table(true));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "cff-cid");
    CHECK(face->glyph_index(U'A') == 1);
    const auto outline = face->glyph_outline(U'A', 16.0);
    REQUIRE(outline.has_value());
    CHECK_FALSE(outline->contours.empty());
    CHECK(outline->advance_x == doctest::Approx(9.6));
}

TEST_CASE("font/cff: CID-keyed CFF 的 FDSelect format 0 路径") {
    const auto bytes = build_cff_font_from_table(build_cid_cff_table(false));
    const auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "cff-cid");
    const auto outline = face->glyph_outline(U'A', 16.0);
    REQUIRE(outline.has_value());
    CHECK_FALSE(outline->contours.empty());
}

TEST_CASE("font/rasterizer: glyf 与 CFF 的同一方形字形逐字节一致") {
    const auto ttf_bytes = build_font();
    const auto ttf_face = FontFace::from_memory(ttf_bytes.data(), ttf_bytes.size());
    const auto cff_bytes = build_cff_font();
    const auto cff_face = FontFace::from_memory(cff_bytes.data(), cff_bytes.size());
    REQUIRE(ttf_face.has_value());
    REQUIRE(cff_face.has_value());

    for (const double size : {16.0, 1000.0}) {
        const auto a = ttf_face->glyph(U'A', size);
        const auto b = cff_face->glyph(U'A', size);
        REQUIRE(a.has_value());
        REQUIRE(b.has_value());
        CHECK(a->left == b->left);
        CHECK(a->top == b->top);
        CHECK(a->bitmap.width() == b->bitmap.width());
        CHECK(a->bitmap.height() == b->bitmap.height());
        CHECK(std::equal(a->bitmap.data(), a->bitmap.data() + a->bitmap.size(),
                         b->bitmap.data()));
    }
}
