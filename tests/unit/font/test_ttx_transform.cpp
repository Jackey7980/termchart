// test_ttx_transform.cpp —— L06 字体写侧：TTX 式 XML 往返（P6）
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/ttx.hpp"
#include "unit/font/p6_fixture.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

namespace pd = termchart::font::parse::detail;

using termchart::ErrorCode;
using termchart::font::parse::TtfFont;
using termchart::font::transform::compile_ttx;
using termchart::font::transform::dump_ttx;
using termchart::font::transform::font_tag;
using termchart::font::transform::read_tables;
using termchart::font::transform::TtxDumpOptions;
using termchart::font::transform::TtxReport;
using termchart::testing::build_font;
using termchart::testing::build_font_full;
using termchart::testing::build_merge_font_b;
using termchart::testing::pack_font;
using termchart::testing::put_u16;
using termchart::testing::put_u32;
using termchart::testing::tag4;
using termchart::testing::unpack_font;

/// 比较两套表：raw/结构化表逐字节相等（glyf/loca 例外——compile 按规范对每
/// 字形 4 字节对齐重排，其语义等价已由加载断言覆盖）；head 跳过
/// checkSumAdjustment 字段（write_sfnt 重算）。
void compare_tables(const std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>>& a,
                    const std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>>& b) {
    REQUIRE(a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(a[i].first == b[i].first);
        if (a[i].first == font_tag("glyf") || a[i].first == font_tag("loca")) {
            continue;
        }
        REQUIRE(a[i].second.size() == b[i].second.size());
        const bool is_head = a[i].first == font_tag("head");
        const bool is_cmap = a[i].first == font_tag("cmap");
        for (std::size_t k = 0; k < a[i].second.size(); ++k) {
            if (is_head && k >= 8 && k <= 11) {
                continue;  // checkSumAdjustment 由 write_sfnt 重算
            }
            if (is_cmap && k >= 20 && k <= 25) {
                continue;  // searchRange/entrySelector/rangeShift 由 encode 规范重算
            }
            if (a[i].second[k] != b[i].second[k]) {
                CHECK_MESSAGE(false, "table tag=" << a[i].first << " index " << k << ": "
                                                  << static_cast<int>(a[i].second[k]) << " vs "
                                                  << static_cast<int>(b[i].second[k]));
                break;
            }
        }
    }
}

}  // namespace

TEST_CASE("font/ttx: dump 结构化全部核心表并携带 raw 报告") {
    const auto bytes = build_font();
    TtxReport report;
    auto xml = dump_ttx(bytes.data(), bytes.size(), {}, &report);
    REQUIRE(xml.has_value());
    CHECK(xml->find("<ttFont sfntVersion=\"0x00010000\">") != std::string::npos);
    CHECK(xml->find("<head>") != std::string::npos);
    CHECK(xml->find("<hhea>") != std::string::npos);
    CHECK(xml->find("<maxp>") != std::string::npos);
    CHECK(xml->find("<hmtx>") != std::string::npos);
    CHECK(xml->find("<cmapFormat4 platformID=\"3\" platEncID=\"1\"") != std::string::npos);
    CHECK(xml->find("<loca>") != std::string::npos);
    CHECK(xml->find("<glyf>") != std::string::npos);
    CHECK(xml->find("<pt x=\"200\" y=\"0\" on=\"1\"/>") != std::string::npos);
    CHECK(report.glyph_count == 3);
    CHECK(report.raw_tables.empty());
    CHECK(report.structured_tables.size() == 7);
    // cmap 映射与 name/mtx 均应逐条出现。
    CHECK(xml->find("<map code=\"0x41\" gid=\"1\"/>") != std::string::npos);
    CHECK(xml->find("<mtx gid=\"1\" advance=\"600\" lsb=\"0\"/>") != std::string::npos);
}

TEST_CASE("font/ttx: compile(dump) 语义等价且通过结构校验") {
    const auto bytes = build_font_full();
    auto xml = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml.has_value());
    auto compiled = compile_ttx(*xml);
    REQUIRE_MESSAGE(compiled.has_value(),
                    "compile err=", static_cast<int>(compiled.error()));

    auto font_res = TtfFont::load(compiled->data(), compiled->size());
    REQUIRE(font_res.has_value());
    const TtfFont& font = *font_res;
    CHECK(font.units_per_em() == 1000.0);
    CHECK(font.glyph_count() == 3);
    CHECK(font.glyph_index(U'A') == 1);
    CHECK(font.glyph_index(U' ') == 2);
    CHECK(font.advance_units(1) == 600);
    auto outline = font.glyph_outline(U'A', 1000.0);
    REQUIRE(outline.has_value());
    // 方形 (200,0)-(400,200)，y 轴翻转到像素空间后高度为 200。
    double min_x = 1e9, max_x = -1e9, min_y = 1e9, max_y = -1e9;
    for (const auto& c : outline->contours) {
        for (const auto& p : c) {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
            min_y = std::min(min_y, p.y);
            max_y = std::max(max_y, p.y);
        }
    }
    CHECK(min_x == doctest::Approx(200.0));
    CHECK(max_x == doctest::Approx(400.0));
    // 像素空间 y 向下：字形主体在基线上方 → 像素 y ∈ [-200, 0]。
    CHECK(-min_y == doctest::Approx(200.0));
    CHECK(-max_y == doctest::Approx(0.0).epsilon(0.01));

    const auto validation = termchart::font::transform::validate_font(compiled->data(),
                                                                      compiled->size());
    CHECK_FALSE(validation.has_errors());
}

TEST_CASE("font/ttx: dump→compile→dump 幂等") {
    const auto bytes = build_font_full();
    auto xml1 = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml1.has_value());
    auto compiled = compile_ttx(*xml1);
    REQUIRE_MESSAGE(compiled.has_value(), "compile err=", static_cast<int>(compiled.error()));
    auto xml2 = dump_ttx(compiled->data(), compiled->size());
    REQUIRE(xml2.has_value());
    // checkSumAdjustment 由 compile 重算，第二次 dump 起值稳定 → 幂等以 xml3 对 xml2。
    auto compiled2 = compile_ttx(*xml2);
    REQUIRE_MESSAGE(compiled2.has_value(), "compile2 err=", static_cast<int>(compiled2.error()));
    auto xml3 = dump_ttx(compiled2->data(), compiled2->size());
    REQUIRE(xml3.has_value());
    CHECK(*xml3 == *xml2);
}

TEST_CASE("font/ttx: 结构化表逐表等价（除 head 校验和调整字段）") {
    const auto bytes = build_font_full();
    auto xml = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml.has_value());
    auto compiled = compile_ttx(*xml);
    REQUIRE(compiled.has_value());
    compare_tables(unpack_font(bytes), unpack_font(*compiled));
}

TEST_CASE("font/ttx: 未知表走 raw hex 原样往返") {
    auto tables = unpack_font(build_font());
    std::vector<std::uint8_t> os2(78, 0);
    os2[0] = 0;
    os2[1] = 2;  // version 2 之类"非结构化清单"内容
    for (int i = 0; i < 78; ++i) {
        os2[i] = static_cast<std::uint8_t>((static_cast<std::size_t>(i) * 7u + 3u) & 0xFFu);
    }
    tables.emplace_back(font_tag("OS/2"), os2);
    const auto bytes = pack_font(std::move(tables));
    TtxReport report;
    auto xml = dump_ttx(bytes.data(), bytes.size(), {}, &report);
    REQUIRE(xml.has_value());
    REQUIRE(report.raw_tables.size() == 1);
    CHECK(report.raw_tables[0] == font_tag("OS/2"));
    auto compiled = compile_ttx(*xml);
    REQUIRE(compiled.has_value());
    const auto out_tables = unpack_font(*compiled);
    bool found = false;
    for (const auto& [tag, data] : out_tables) {
        if (tag == font_tag("OS/2")) {
            found = true;
            REQUIRE(data.size() == os2.size());
            CHECK(data == os2);  // raw 表逐字节原样
        }
    }
    CHECK(found);
}

TEST_CASE("font/ttx: 复合字形往返与重定基无关的坐标保留") {
    const auto bytes = build_merge_font_b();
    auto xml = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml.has_value());
    CHECK(xml->find("<component flags=\"0x0002\" gid=\"1\" arg1=\"30\" arg2=\"20\"/>") !=
          std::string::npos);
    auto compiled = compile_ttx(*xml);
    REQUIRE_MESSAGE(compiled.has_value(),
                    "composite compile err=", static_cast<int>(compiled.error()));
    auto font_res = TtfFont::load(compiled->data(), compiled->size());
    REQUIRE(font_res.has_value());
    const TtfFont& font = *font_res;
    auto outline = font.glyph_outline_by_id(2, 1000.0);
    REQUIRE(outline.has_value());
    double min_x = 1e9, max_x = -1e9;
    for (const auto& c : outline->contours) {
        for (const auto& p : c) {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
        }
    }
    CHECK(min_x == doctest::Approx(30.0));
    CHECK(max_x == doctest::Approx(330.0));
}

TEST_CASE("font/ttx: 字节点号匹配复合分量（ARGS_ARE_XY_VALUES=0）往返保留") {
    const auto bytes = termchart::testing::build_point_match_font();
    auto xml = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml.has_value());
    CHECK(xml->find("<component flags=\"0x0000\" gid=\"1\" arg1=\"2\" arg2=\"0\"/>") !=
          std::string::npos);
    auto compiled = compile_ttx(*xml);
    REQUIRE_MESSAGE(compiled.has_value(), "compile err=", static_cast<int>(compiled.error()));
    auto font_res = TtfFont::load(compiled->data(), compiled->size());
    REQUIRE(font_res.has_value());
    auto outline = font_res->glyph_outline_by_id(2, 1000.0);
    REQUIRE(outline.has_value());
    double min_x = 1e9, max_x = -1e9;
    for (const auto& contour : outline->contours) {
        for (const auto& p : contour) {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
        }
    }
    CHECK(min_x == doctest::Approx(200.0));
    CHECK(max_x == doctest::Approx(600.0));
}

TEST_CASE("font/ttx: 负例——坏 XML / 未知元素 / 重复表 / 坏 hex / 零表 / 越界 face") {
    const auto bytes = build_font();

    CHECK(compile_ttx("this is not xml").error() == ErrorCode::ParseError);
    CHECK(compile_ttx("<font><head/></font>").error() == ErrorCode::ParseError);
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\"/>").error() ==
          ErrorCode::InvalidArgument);
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\"><foo bar=\"1\"/></ttFont>")
              .error() == ErrorCode::ParseError);
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\">"
                      "<head><version value=\"0x00010000\"/></head>"
                      "<head><version value=\"0x00010000\"/></head></ttFont>")
              .error() == ErrorCode::ParseError);
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\">"
                      "<raw tag=\"OS/2\"><hexdata>0F0</hexdata></raw></ttFont>")
              .error() == ErrorCode::ParseError);  // 奇数长度 hex
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\">"
                      "<raw tag=\"OS/2\"><hexdata>ZZ</hexdata></raw></ttFont>")
              .error() == ErrorCode::ParseError);  // 非法字符

    TtxDumpOptions bad_face;
    bad_face.face_index = 9;
    CHECK(dump_ttx(bytes.data(), bytes.size(), bad_face).error() == ErrorCode::OutOfRange);
}

TEST_CASE("font/ttx: compile 忽略旧 loca 偏移、按重编码 glyf 重建（条目数仍须匹配）") {
    // 真实字体中 glyf 坐标重编码会改变字形字节长度（如短向量→16 位增量、
    // REPEAT 展开、复合分量规范化），旧 loca 偏移必然失效；compile 只校验
    // loca 条目数，输出 loca 必须由重编码后的 glyf offsets 重建。
    const auto bytes = build_font_full();
    auto xml = dump_ttx(bytes.data(), bytes.size());
    REQUIRE(xml.has_value());
    const auto baseline = compile_ttx(*xml);
    REQUIRE(baseline.has_value());

    // 用同样的条目数、故意写错的旧 loca 偏移（例如 0 / 100 / 200 / ...）。
    std::string stale = *xml;
    const std::size_t b = stale.find("  <loca>\n");
    const std::size_t e = stale.find("  </loca>\n", b);
    REQUIRE(b != std::string::npos);
    REQUIRE(e != std::string::npos);
    std::string replacement = "  <loca>\n";
    const std::size_t entries = 4;  // build_font_full 3 个字形 + 末尾哨兵
    for (std::size_t i = 0; i < entries; ++i) {
        replacement += "    <entry index=\"" + std::to_string(i) + "\" offset=\"" +
                       std::to_string(i * 100 + 37) + "\"/>\n";
    }
    stale.replace(b, e - b, replacement);
    auto compiled = compile_ttx(stale);
    REQUIRE_MESSAGE(compiled.has_value(),
                    "stale loca compile err=", static_cast<int>(compiled.error()));
    // 输出 font 与原 compile 完全一致（包括 loca 重建结果）。
    CHECK(*compiled == *baseline);
    auto font_res = TtfFont::load(compiled->data(), compiled->size());
    REQUIRE(font_res.has_value());
    CHECK(font_res->glyph_index(U'A') == 1);

    // 条目数不符仍必须拒绝。
    std::string fewer = *xml;
    const std::size_t fb = fewer.find("  <loca>\n");
    const std::size_t fe = fewer.find("  </loca>\n", fb);
    fewer.replace(fb, fe - fb, "  <loca>\n    <entry index=\"0\" offset=\"0\"/>\n");
    CHECK(compile_ttx(fewer).error() == ErrorCode::ParseError);
}

TEST_CASE("font/ttx: head 字段校验（unitsPerEm 越界被拒绝）") {
    CHECK(compile_ttx("<ttFont sfntVersion=\"0x00010000\">"
                      "<head><version value=\"0x00010000\"/>"
                      "<fontRevision value=\"0x00010000\"/>"
                      "<magicNumber value=\"0x5F0F3CF5\"/>"
                      "<flags value=\"3\"/><unitsPerEm value=\"8\"/>"
                      "<created value=\"0\"/><modified value=\"0\"/>"
                      "<xMin value=\"0\"/><yMin value=\"0\"/>"
                      "<xMax value=\"100\"/><yMax value=\"100\"/>"
                      "<macStyle value=\"0\"/><lowestRecPPEM value=\"8\"/>"
                      "<fontDirectionHint value=\"2\"/>"
                      "<indexToLocFormat value=\"1\"/>"
                      "<glyphDataFormat value=\"0\"/></head></ttFont>")
              .error() == ErrorCode::ParseError);
}
