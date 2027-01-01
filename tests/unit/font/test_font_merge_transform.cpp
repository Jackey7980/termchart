// test_font_merge_transform.cpp —— L06 字体写侧：glyf 字体合并（P6）
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_merge.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "unit/font/p6_fixture.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::parse::TtfFont;
using termchart::font::transform::font_tag;
using termchart::font::transform::MergeInput;
using termchart::font::transform::MergeOptions;
using termchart::font::transform::merge_fonts;
using termchart::font::transform::MergeReport;
using termchart::testing::build_font;
using termchart::testing::build_font_full;
using termchart::testing::build_merge_font_b;
using termchart::testing::put_i16;
using termchart::testing::put_u16;
using termchart::testing::put_u32;
using termchart::testing::rd16;
using termchart::testing::tag4;
using termchart::testing::unpack_font;

MergeInput input_of(const std::vector<std::uint8_t>& bytes) {
    MergeInput in;
    in.data = bytes.data();
    in.size = bytes.size();
    return in;
}

/// 收集轮廓外接框（像素空间，y 向下）。
struct BBox {
    double min_x = 0;
    double max_x = 0;
};

BBox outline_bbox_x(const termchart::font::parse::GlyphOutline& outline) {
    BBox box;
    bool first = true;
    for (const auto& c : outline.contours) {
        for (const auto& p : c) {
            if (first) {
                box.min_x = box.max_x = p.x;
                first = false;
            } else {
                box.min_x = std::min(box.min_x, p.x);
                box.max_x = std::max(box.max_x, p.x);
            }
        }
    }
    return box;
}

/// 构造 unitsPerEm 不同的字体 B 变体（把 head.unitsPerEm 改为 2000）。
std::vector<std::uint8_t> build_merge_font_b_upem2000() {
    auto tables = unpack_font(build_merge_font_b());
    for (auto& [tag, data] : tables) {
        if (tag == tag4('h', 'e', 'a', 'd')) {
            REQUIRE(data.size() >= 20);
            data[18] = 0x07;
            data[19] = 0xD0;  // 2000
        }
    }
    return termchart::testing::pack_font(std::move(tables));
}

}  // namespace

TEST_CASE("font/merge: 双字体合并——字形拼接、码点重映射与复合重定基") {
    const auto a = build_font_full();
    const auto b = build_merge_font_b();
    const std::vector<MergeInput> inputs = {input_of(a), input_of(b)};
    MergeReport report;
    auto merged = merge_fonts(inputs, {}, &report);
    REQUIRE(merged.has_value());

    CHECK(report.input_faces == 2);
    REQUIRE(report.glyph_counts.size() == 2);
    CHECK(report.glyph_counts[0] == 3);
    CHECK(report.glyph_counts[1] == 3);
    CHECK(report.num_glyphs == 6);
    CHECK(report.codepoint_conflicts == 0);
    // kern 等不存在，但 DSIG/可变/hinting 均未出现 → dropped 允许为空。
    CHECK(std::is_sorted(report.dropped_tables.begin(), report.dropped_tables.end()));

    auto font_res = TtfFont::load(merged->data(), merged->size());
    REQUIRE(font_res.has_value());
    const TtfFont& font = *font_res;
    CHECK(font.glyph_count() == 6);
    CHECK(font.units_per_em() == 1000.0);
    // 码点重映射：A 字体 'A'→1 / ' '→2；B 字体 'B'→4 / 'C'→5。
    CHECK(font.glyph_index(U'A') == 1);
    CHECK(font.glyph_index(U' ') == 2);
    CHECK(font.glyph_index(U'B') == 4);
    CHECK(font.glyph_index(U'C') == 5);
    // 步进宽来自各自源字体。
    CHECK(font.advance_units(1) == 600);
    CHECK(font.advance_units(4) == 400);
    CHECK(font.advance_units(5) == 400);
    // 简单字形轮廓原样。
    auto a_outline = font.glyph_outline(U'A', 1000.0);
    REQUIRE(a_outline.has_value());
    const BBox a_box = outline_bbox_x(*a_outline);
    CHECK(a_box.min_x == doctest::Approx(200.0));
    CHECK(a_box.max_x == doctest::Approx(400.0));
    // 复合字形重定基：源 glyph 2 引用 glyph 1（偏移 30,20）→ 新 glyph 5 引用新 glyph 4。
    auto c_outline = font.glyph_outline(U'C', 1000.0);
    REQUIRE(c_outline.has_value());
    const BBox c_box = outline_bbox_x(*c_outline);
    CHECK(c_box.min_x == doctest::Approx(30.0));
    CHECK(c_box.max_x == doctest::Approx(330.0));

    const auto validation =
        termchart::font::transform::validate_font(merged->data(), merged->size());
    CHECK_FALSE(validation.has_errors());
}

TEST_CASE("font/merge: cmap 碰撞 FirstWins 计数与 Error 报错") {
    const auto a = build_font_full();
    const auto b = build_font_full();  // 同 cmap（'A'→1、' '→2）必然碰撞

    MergeOptions first_wins;
    MergeReport report;
    auto merged = merge_fonts({input_of(a), input_of(b)}, first_wins, &report);
    REQUIRE(merged.has_value());
    CHECK(report.codepoint_conflicts == 2);  // 'A' 与 ' ' 均撞
    auto font_res = TtfFont::load(merged->data(), merged->size());
    REQUIRE(font_res.has_value());
    const TtfFont& font = *font_res;
    CHECK(font.glyph_index(U'A') == 1);  // 先输入赢

    MergeOptions strict;
    strict.cmap_collisions = MergeOptions::CollisionPolicy::Error;
    auto rejected = merge_fonts({input_of(a), input_of(b)}, strict);
    REQUIRE_FALSE(rejected.has_value());
    CHECK(rejected.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("font/merge: family_name 覆盖与负例") {
    const auto a = build_font();
    const auto b = build_merge_font_b();

    MergeOptions renamed;
    renamed.family_name = "Merged Family";
    auto merged = merge_fonts({input_of(a), input_of(b)}, renamed);
    REQUIRE(merged.has_value());
    const auto tables = unpack_font(*merged);
    bool has_name = false;
    for (const auto& [tag, data] : tables) {
        if (tag == font_tag("name")) {
            has_name = true;
            // build_name_table 的 family 记录（platform 3/1，UTF-16BE，ASCII 每字符
            // 前导 0x00）：字符串区应含 'M' 前导零字节。
            bool found_m = false;
            for (std::size_t i = 0; i + 1 < data.size(); ++i) {
                if (data[i] == 0x00 && data[i + 1] == 'M') {
                    found_m = true;
                }
            }
            CHECK(found_m);
        }
    }
    CHECK(has_name);

    // 单输入。
    CHECK(merge_fonts({input_of(a)}).error() == ErrorCode::InvalidArgument);
    // CFF flavor 输入。
    const auto otto = termchart::testing::pack_font(unpack_font(build_font()),
                                                    0x4F54544Fu);  // 'OTTO'
    CHECK(merge_fonts({input_of(a), input_of(otto)}).error() == ErrorCode::Unsupported);
    // UPEM 不一致。
    const auto b2000 = build_merge_font_b_upem2000();
    CHECK(merge_fonts({input_of(a), input_of(b2000)}).error() == ErrorCode::InvalidArgument);
    // 空输入指针。
    MergeInput bad;
    bad.data = nullptr;
    bad.size = 16;
    CHECK(merge_fonts({input_of(a), bad}).error() == ErrorCode::InvalidArgument);
}
