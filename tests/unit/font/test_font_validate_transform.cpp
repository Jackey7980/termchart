// test_font_validate_transform.cpp —— L06 字体写侧：字体结构校验（font_validate）
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/woff_writer.hpp"
#include "unit/font/synthetic_font.hpp"
#include "unit/font/transform_fixture.hpp"

namespace {

using termchart::font::transform::FontIssueSeverity;
using termchart::font::transform::FontValidation;
using termchart::font::transform::SfntTable;
using termchart::font::transform::font_tag;
using termchart::font::transform::format_validation;
using termchart::font::transform::read_tables;
using termchart::font::transform::to_woff;
using termchart::font::transform::to_woff2;
using termchart::font::transform::validate_font;
using termchart::font::transform::write_sfnt;
using termchart::font::transform::write_ttc;
using termchart::testing::append_required_tables;
using termchart::testing::build_font;

std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

std::vector<SfntTable> base_tables() {
    const auto font = build_font();
    auto res = read_tables(font.data(), font.size(), 0);
    REQUIRE(res.has_value());
    auto tables = *res;
    append_required_tables(tables);
    return tables;
}

std::vector<std::uint8_t> valid_ttf() {
    auto out = write_sfnt(0x00010000u, base_tables());
    REQUIRE(out.has_value());
    return *out;
}

std::size_t table_offset(const std::vector<std::uint8_t>& font, std::uint32_t tag) {
    const std::uint16_t n = static_cast<std::uint16_t>((font[4] << 8) | font[5]);
    for (std::uint16_t i = 0; i < n; ++i) {
        if (rd32(font, 12 + 16u * i) == tag) return rd32(font, 12 + 16u * i + 8);
    }
    return 0;
}

bool has_error_for(const FontValidation& v, std::uint32_t tag) {
    for (const auto& issue : v.issues) {
        if (issue.severity == FontIssueSeverity::Error && issue.table_tag == tag) return true;
    }
    return false;
}

void patch32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 24);
    v[at + 1] = static_cast<std::uint8_t>((x >> 16) & 0xFF);
    v[at + 2] = static_cast<std::uint8_t>((x >> 8) & 0xFF);
    v[at + 3] = static_cast<std::uint8_t>(x & 0xFF);
}

}  // namespace

TEST_CASE("font_validate: 合法 TTF 通过且识别格式") {
    const auto font = valid_ttf();
    const auto v = validate_font(font);
    INFO(format_validation(v));
    CHECK(v.ok);
    CHECK(!v.has_errors());
    CHECK(v.format == "TrueType");
    CHECK(v.face_count == 1);
    CHECK(v.issues.empty());
    const auto v2 = validate_font(font.data(), font.size());
    CHECK(v2.ok);
    CHECK(v2.format == "TrueType");
}

TEST_CASE("font_validate: 未知签名、截断与空输入报错且不崩溃") {
    const std::vector<std::uint8_t> junk = {'A', 'B', 'C', 'D', 0, 0, 0, 0, 0, 0, 0, 0};
    const auto v = validate_font(junk);
    CHECK(!v.ok);
    CHECK(v.face_count == 1);
    CHECK(v.has_errors());

    const auto font = valid_ttf();
    const auto trunc = validate_font(font.data(), 40);
    INFO(format_validation(trunc));
    CHECK(!trunc.ok);
    CHECK(trunc.has_errors());

    const auto empty = validate_font(nullptr, 0);
    CHECK(!empty.ok);
    CHECK(empty.has_errors());
}

TEST_CASE("font_validate: 缺必需表与坏目录校验和报 Error") {
    auto tables = base_tables();
    std::vector<SfntTable> no_maxp;
    for (const auto& t : tables) {
        if (t.tag != font_tag("maxp")) no_maxp.push_back(t);
    }
    auto font = write_sfnt(0x00010000u, no_maxp);
    REQUIRE(font.has_value());
    const auto v = validate_font(*font);
    INFO(format_validation(v));
    CHECK(!v.ok);
    CHECK(has_error_for(v, font_tag("maxp")));

    auto broken = valid_ttf();
    broken[12 + 4] ^= 0xFF;
    const auto vb = validate_font(broken);
    INFO(format_validation(vb));
    CHECK(!vb.ok);
    CHECK(vb.has_errors());
}

TEST_CASE("font_validate: head 魔数与 checkSumAdjustment") {
    auto font = valid_ttf();
    const std::size_t head_off = table_offset(font, font_tag("head"));
    REQUIRE(head_off != 0);

    auto bad_magic = font;
    bad_magic[head_off + 12] ^= 0xFF;
    const auto vm = validate_font(bad_magic);
    INFO(format_validation(vm));
    CHECK(!vm.ok);
    CHECK(has_error_for(vm, font_tag("head")));

    auto bad_adj = font;
    bad_adj[head_off + 8] ^= 0x55;
    const auto va = validate_font(bad_adj);
    INFO(format_validation(va));
    CHECK(!va.ok);
    bool mentions = false;
    for (const auto& issue : va.issues) {
        if (issue.message.find("checkSumAdjustment") != std::string::npos) mentions = true;
    }
    CHECK(mentions);
}

TEST_CASE("font_validate: loca 单调性损坏报错") {
    auto font = valid_ttf();
    const std::size_t loca_off = table_offset(font, font_tag("loca"));
    REQUIRE(loca_off != 0);
    // short loca：每项 2 字节；把 glyph 2 的偏移改回 0 造成非单调。
    font[loca_off + 4] = 0;
    font[loca_off + 5] = 0;
    const auto v = validate_font(font);
    INFO(format_validation(v));
    CHECK(!v.ok);
    CHECK(v.has_errors());
}

TEST_CASE("font_validate: TTC 与坏 TTC 头") {
    const auto tables = base_tables();
    auto ttc = write_ttc({{0x00010000u, tables}, {0x00010000u, tables}});
    REQUIRE(ttc.has_value());
    const auto v = validate_font(*ttc);
    INFO(format_validation(v));
    CHECK(v.ok);
    CHECK(v.format == "TTC");
    CHECK(v.face_count == 2);

    auto bad = *ttc;
    patch32(bad, 8, 0);  // numFonts = 0
    const auto vb = validate_font(bad);
    CHECK(!vb.ok);
    CHECK(vb.has_errors());
}

TEST_CASE("font_validate: WOFF 1.0 / WOFF2 容器校验与损坏检测") {
    const auto font = valid_ttf();
    auto woff = to_woff(font.data(), font.size());
    auto woff2 = to_woff2(font.data(), font.size());
    REQUIRE(woff.has_value());
    REQUIRE(woff2.has_value());
    const auto v1 = validate_font(*woff);
    INFO(format_validation(v1));
    CHECK(v1.ok);
    CHECK(v1.format.find("WOFF 1.0") != std::string::npos);
    const auto v2 = validate_font(*woff2);
    INFO(format_validation(v2));
    CHECK(v2.ok);
    CHECK(v2.format.find("WOFF 2.0") != std::string::npos);

    // 截断 WOFF 头部之后的数据导致解压失败。
    auto bad = *woff;
    bad.resize(bad.size() - 4);
    const auto vb = validate_font(bad);
    INFO(format_validation(vb));
    CHECK(!vb.ok);

    auto bad2 = *woff2;
    bad2.resize(bad2.size() - 4);
    const auto vb2 = validate_font(bad2);
    CHECK(!vb2.ok);
}

TEST_CASE("font_validate: format_validation 输出分级前缀") {
    const auto font = valid_ttf();
    CHECK(format_validation(validate_font(font)).empty());
    auto bad = font;
    bad[12 + 4] ^= 0xFF;
    const auto text = format_validation(validate_font(bad));
    CHECK(!text.empty());
    CHECK(text.find("E [") != std::string::npos);
}
