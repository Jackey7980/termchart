// test_subset_transform.cpp —— L06 字体写侧：字体子集化（subset_font）
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/cff_common.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/subset.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

namespace pd = termchart::font::parse::detail;

using termchart::ErrorCode;
using termchart::font::transform::SfntTable;
using termchart::font::transform::SubsetReport;
using termchart::font::transform::SubsetRequest;
using termchart::font::transform::font_tag;
using termchart::font::transform::read_tables;
using termchart::font::transform::subset_font;
using termchart::font::transform::subset_font_by_codepoints;
using termchart::font::transform::write_sfnt;
using termchart::testing::build_font;
using termchart::testing::put_u16;
using termchart::testing::put_u32;

std::uint16_t be16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}

std::uint32_t be32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

void write16(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 8);
    v[at + 1] = static_cast<std::uint8_t>(x & 0xFF);
}

const SfntTable* find_table(const std::vector<SfntTable>& tables, std::uint32_t tag) {
    for (const auto& t : tables) {
        if (t.tag == tag) return &t;
    }
    return nullptr;
}

std::vector<SfntTable> base_tables() {
    const auto font = build_font();
    auto res = read_tables(font.data(), font.size(), 0);
    REQUIRE(res.has_value());
    return *res;
}

struct SvgSpec {
    std::uint16_t first = 1;
    std::uint16_t last = 1;
    std::string doc;
};

// 规范 SVG 表（version 0）：10 字节头 + 文档索引 + 文档。
std::vector<std::uint8_t> build_svg_table(const std::vector<SvgSpec>& docs) {
    std::vector<std::uint8_t> svg;
    put_u16(svg, 0);   // version
    put_u32(svg, 10);  // offsetToSVGDocIndex
    put_u32(svg, 0);   // reserved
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

std::uint32_t crc32_calc(const std::uint8_t* p, std::size_t n) {
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

std::string gzip_stored(const std::string& doc) {
    std::vector<std::uint8_t> out = {0x1F, 0x8B, 0x08, 0x00, 0, 0, 0, 0, 0, 0x03};
    out.push_back(0x01);
    const std::uint16_t len = static_cast<std::uint16_t>(doc.size());
    const std::uint16_t nlen = static_cast<std::uint16_t>(~len);
    out.push_back(static_cast<std::uint8_t>(len & 0xFF));
    out.push_back(static_cast<std::uint8_t>(len >> 8));
    out.push_back(static_cast<std::uint8_t>(nlen & 0xFF));
    out.push_back(static_cast<std::uint8_t>(nlen >> 8));
    out.insert(out.end(), doc.begin(), doc.end());
    const std::uint32_t crc =
        crc32_calc(reinterpret_cast<const std::uint8_t*>(doc.data()), doc.size());
    const std::uint32_t isize = static_cast<std::uint32_t>(doc.size());
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFF));
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>((isize >> (8 * i)) & 0xFF));
    return std::string(out.begin(), out.end());
}

// 在合成 TTF 基础上追加一个复合字形（gid 3，引用 gid 2）并重建 loca/hmtx/maxp。
std::vector<std::uint8_t> build_ttf_with_composite() {
    std::vector<SfntTable> tables = base_tables();
    const SfntTable* glyf_t = find_table(tables, font_tag("glyf"));
    REQUIRE(glyf_t != nullptr);
    std::vector<std::uint8_t> glyf = glyf_t->data;
    // 原 glyf：g0 [0,10) 空、g1 [10,44) 方形、g2 [44,54) 空。
    const std::uint32_t comp_off = static_cast<std::uint32_t>(glyf.size());
    // 复合字形头：numberOfContours = -1，bbox 200,0,400,200。
    put_u16(glyf, 0xFFFF);
    put_u16(glyf, 200);
    put_u16(glyf, 0);
    put_u16(glyf, 400);
    put_u16(glyf, 200);
    put_u16(glyf, 0x0003);  // ARG_1_AND_2_ARE_WORDS | ARGS_ARE_XY_VALUES
    put_u16(glyf, 2);       // 引用 gid 2
    put_u16(glyf, 0);
    put_u16(glyf, 0);
    const std::uint32_t comp_end = static_cast<std::uint32_t>(glyf.size());
    if (glyf.size() % 2 != 0) glyf.push_back(0);

    std::vector<std::uint8_t> loca;
    const std::uint32_t locs[5] = {0, 10, 44, 54, comp_end};
    for (int i = 0; i < 5; ++i) put_u16(loca, static_cast<std::uint16_t>(locs[i] / 2));
    (void)comp_off;

    std::vector<std::uint8_t> hhea = find_table(tables, font_tag("hhea"))->data;
    write16(hhea, 34, 4);  // numberOfHMetrics = 4
    std::vector<std::uint8_t> hmtx = find_table(tables, font_tag("hmtx"))->data;
    put_u16(hmtx, 600);
    put_u16(hmtx, 0);
    std::vector<std::uint8_t> maxp = find_table(tables, font_tag("maxp"))->data;
    write16(maxp, 4, 4);  // numGlyphs = 4

    for (auto& t : tables) {
        if (t.tag == font_tag("glyf")) t.data = glyf;
        if (t.tag == font_tag("loca")) t.data = loca;
        if (t.tag == font_tag("hhea")) t.data = hhea;
        if (t.tag == font_tag("hmtx")) t.data = hmtx;
        if (t.tag == font_tag("maxp")) t.data = maxp;
    }
    auto out = write_sfnt(0x00010000u, tables);
    REQUIRE(out.has_value());
    return *out;
}

// 最小 CFF1 表：3 个字形（gid 0 空、gid 1 有 charstring、gid 2 空），charset 默认。
std::vector<std::uint8_t> build_min_cff_table() {
    std::vector<std::uint8_t> cff;
    cff.insert(cff.end(), {1, 0, 4, 1});  // header
    put_u16(cff, 1);
    cff.push_back(1);
    cff.push_back(1);
    cff.push_back(5);
    const char name[] = "Test";
    cff.insert(cff.end(), name, name + 4);  // Name INDEX
    const std::uint32_t cs_off = 28;
    std::vector<std::uint8_t> top;
    top.push_back(29);
    put_u32(top, cs_off);
    top.push_back(17);  // CharStrings
    put_u16(cff, 1);
    cff.push_back(1);
    cff.push_back(1);
    cff.push_back(static_cast<std::uint8_t>(1 + top.size()));
    cff.insert(cff.end(), top.begin(), top.end());
    put_u16(cff, 0);  // String INDEX
    put_u16(cff, 0);  // Global Subr INDEX
    REQUIRE(cff.size() == cs_off);
    // CharStrings INDEX：item0 空、item1 = endchar（0x0E）、item2 空。
    put_u16(cff, 3);
    cff.push_back(1);
    cff.push_back(1);
    cff.push_back(1);
    cff.push_back(2);
    cff.push_back(2);
    cff.push_back(14);
    return cff;
}

std::vector<std::uint8_t> build_otf_cff() {
    std::vector<SfntTable> tables;
    for (auto& t : base_tables()) {
        if (t.tag == font_tag("glyf") || t.tag == font_tag("loca")) continue;
        tables.push_back(std::move(t));
    }
    tables.push_back(SfntTable{font_tag("CFF "), build_min_cff_table()});
    auto out = write_sfnt(font_tag("OTTO"), tables);
    REQUIRE(out.has_value());
    return *out;
}

}  // namespace

TEST_CASE("subset_font: TTF 按码点保留并重建度量与 cmap") {
    const auto font = build_font();
    SubsetReport report;
    SubsetRequest req;
    req.codepoints = {U'A'};
    auto res = subset_font(font.data(), font.size(), req, &report);
    REQUIRE(res.has_value());
    CHECK(report.original_glyph_count == 3);
    CHECK(report.glyph_count == 2);
    CHECK(report.cff_outline == false);
    CHECK(report.dropped_tables.empty());

    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->flavor() == 0x00010000u);
    CHECK(reader->glyph_count() == 2);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->glyph_index(U' ') == 0);
    CHECK(reader->advance_units(0) == 500);
    CHECK(reader->advance_units(1) == 600);
    CHECK(reader->cmap_map().count(0x41u) == 1);
    CHECK(reader->cmap_map().count(0x20u) == 0);

    // 输出能被规范重写（校验和与目录合法）。
    auto norm = termchart::font::transform::normalize_sfnt(res->data(), res->size());
    REQUIRE(norm.has_value());
}

TEST_CASE("subset_font: 空码点集只保留 .notdef") {
    const auto font = build_font();
    SubsetRequest req;
    auto res = subset_font(font.data(), font.size(), req);
    REQUIRE(res.has_value());
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 1);
    CHECK(reader->cmap_map().empty());
}

TEST_CASE("subset_font: 便捷重载 subset_font_by_codepoints") {
    const auto font = build_font();
    auto res = subset_font_by_codepoints(font.data(), font.size(), {U' '});
    REQUIRE(res.has_value());
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 2);
    CHECK(reader->glyph_index(U' ') == 1);
    CHECK(reader->glyph_index(U'A') == 0);
}

TEST_CASE("subset_font: TTF 复合字形闭包并重映射组件字形号") {
    const auto font = build_ttf_with_composite();
    SubsetRequest req;
    req.glyphs = {3};
    SubsetReport report;
    auto res = subset_font(font.data(), font.size(), req, &report);
    REQUIRE(res.has_value());
    // .notdef(0) + 被引用的 gid 2 + 复合字形 3。
    CHECK(report.glyph_count == 3);
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    const auto loca = reader->table(font_tag("loca"));
    const auto glyf = reader->table(font_tag("glyf"));
    REQUIRE(loca.valid());
    REQUIRE(glyf.valid());
    // 输出 loca 为 long 格式（indexToLocFormat = 1）。
    const std::vector<std::uint8_t> loca_v(loca.data, loca.data + loca.length);
    const std::vector<std::uint8_t> glyf_v(glyf.data, glyf.data + glyf.length);
    const std::uint32_t a = be32(loca_v, 4 * 2);
    const std::uint32_t b = be32(loca_v, 4 * 3);
    REQUIRE(b > a);
    std::vector<std::uint8_t> comp(glyf_v.begin() + a, glyf_v.begin() + b);
    REQUIRE(comp.size() >= 14);
    CHECK(be16(comp, 0) == 0xFFFF);
    // 组件 glyphIndex 已由旧 2 重映射为新 1。
    CHECK(be16(comp, 12) == 1);
}

TEST_CASE("subset_font: CFF 轮廓子集重建 CharStrings 与 Top DICT 偏移") {
    const auto font = build_otf_cff();
    SubsetReport report;
    SubsetRequest req;
    req.codepoints = {U'A'};
    auto res = subset_font(font.data(), font.size(), req, &report);
    REQUIRE(res.has_value());
    CHECK(report.cff_outline == true);
    CHECK(report.original_glyph_count == 3);
    CHECK(report.glyph_count == 2);
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->flavor() == font_tag("OTTO"));
    CHECK(reader->glyph_count() == 2);
    CHECK(reader->glyph_index(U'A') == 1);
    const auto cff = reader->table(font_tag("CFF "));
    REQUIRE(cff.valid());
    const std::vector<std::uint8_t> raw(cff.data, cff.data + cff.length);
    // CFF 头 → Name INDEX → Top DICT INDEX → 取 CharStrings 偏移与字符串索引。
    const std::size_t hdr = raw[2];
    REQUIRE(hdr >= 4);
    const auto name = pd::parse_index(raw.data(), raw.size(), hdr);
    REQUIRE(name.has_value());
    const auto top = pd::parse_index(raw.data(), raw.size(), name->next);
    REQUIRE(top.has_value());
    REQUIRE(top->items.size() == 1);
    const auto dict = pd::parse_dict(raw.data() + top->items[0].offset, top->items[0].length);
    REQUIRE(dict.has_value());
    double cs_off = 0.0;
    REQUIRE(pd::dict_value(*dict, 17, 0, cs_off));
    const auto cs = pd::parse_index(raw.data(), raw.size(), static_cast<std::size_t>(cs_off));
    REQUIRE(cs.has_value());
    CHECK(cs->items.size() == 2);
    // 子集第 2 个字形的 charstring 仍是原 gid 1 的 endchar。
    REQUIRE(cs->items[1].length == 1);
    CHECK(raw[cs->items[1].offset] == 14);
}

TEST_CASE("subset_font: 布局表默认丢弃并记录，保留时返回 Unsupported") {
    auto tables = base_tables();
    tables.push_back(SfntTable{font_tag("GSUB"), {0, 1, 0, 0}});
    tables.push_back(SfntTable{font_tag("DSIG"), {0, 0, 0, 1, 0, 0, 0, 0}});
    termchart::font::transform::SfntWriteOptions wopts;
    wopts.drop_dsig = false;
    auto font = write_sfnt(0x00010000u, tables, wopts);
    REQUIRE(font.has_value());

    SubsetRequest req;
    req.codepoints = {U'A'};
    SubsetReport report;
    auto res = subset_font(font->data(), font->size(), req, &report);
    REQUIRE(res.has_value());
    CHECK(std::find(report.dropped_tables.begin(), report.dropped_tables.end(),
                    font_tag("GSUB")) != report.dropped_tables.end());
    CHECK(std::find(report.dropped_tables.begin(), report.dropped_tables.end(),
                    font_tag("DSIG")) != report.dropped_tables.end());
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(!reader->has(font_tag("GSUB")));
    CHECK(!reader->has(font_tag("DSIG")));

    req.drop_layout_tables = false;
    auto err = subset_font(font->data(), font->size(), req);
    REQUIRE(!err.has_value());
    CHECK(err.error() == ErrorCode::Unsupported);
}

TEST_CASE("subset_font: COLR v0 闭包与重映射、keep_color_tables=false 时丢弃") {
    auto tables = base_tables();
    // COLR v0：base gid 1 → layer gid 2。
    std::vector<std::uint8_t> colr;
    put_u16(colr, 0);   // version
    put_u16(colr, 1);   // numBaseGlyphRecords
    put_u32(colr, 14);  // baseGlyphRecordsOffset
    put_u32(colr, 20);  // layerRecordsOffset
    put_u16(colr, 1);   // numLayerRecords
    put_u16(colr, 1);
    put_u16(colr, 0);
    put_u16(colr, 1);
    put_u16(colr, 2);
    put_u16(colr, 0);
    tables.push_back(SfntTable{font_tag("COLR"), colr});
    tables.push_back(SfntTable{font_tag("CPAL"), {0, 0}});
    auto font = write_sfnt(0x00010000u, tables);
    REQUIRE(font.has_value());

    SubsetRequest req;
    req.codepoints = {U'A'};  // 只请求 gid 1，层字形 gid 2 应由 COLR 闭包带入
    SubsetReport report;
    auto res = subset_font(font->data(), font->size(), req, &report);
    REQUIRE(res.has_value());
    CHECK(report.glyph_count == 3);
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    const auto out_colr = reader->table(font_tag("COLR"));
    REQUIRE(out_colr.valid());
    const std::vector<std::uint8_t> cv(out_colr.data, out_colr.data + out_colr.length);
    REQUIRE(cv.size() >= 24);
    CHECK(be16(cv, 2) == 1);
    CHECK(be16(cv, 14) == 1);  // 新 base gid
    CHECK(be16(cv, 20) == 2);  // 新 layer gid
    CHECK(reader->has(font_tag("CPAL")));

    req.keep_color_tables = false;
    SubsetReport report2;
    auto res2 = subset_font(font->data(), font->size(), req, &report2);
    REQUIRE(res2.has_value());
    CHECK(report2.glyph_count == 2);  // 层字形不再被带入
    CHECK(std::find(report2.dropped_tables.begin(), report2.dropped_tables.end(),
                    font_tag("COLR")) != report2.dropped_tables.end());
    CHECK(std::find(report2.dropped_tables.begin(), report2.dropped_tables.end(),
                    font_tag("CPAL")) != report2.dropped_tables.end());
    auto reader2 = pd::SfntReader::open(res2->data(), res2->size());
    REQUIRE(reader2.has_value());
    CHECK(!reader2->has(font_tag("COLR")));
    CHECK(!reader2->has(font_tag("CPAL")));
}

TEST_CASE("subset_font: 非法输入与越界字形号报错") {
    const auto font = build_font();
    SubsetRequest req;
    auto bad = subset_font(nullptr, 16, req);
    REQUIRE(!bad.has_value());
    CHECK(bad.error() == ErrorCode::InvalidArgument);

    auto corrupt = subset_font(font.data(), 8, req);
    REQUIRE(!corrupt.has_value());
    CHECK((corrupt.error() == ErrorCode::ParseError ||
           corrupt.error() == ErrorCode::InvalidArgument));

    req.glyphs = {99};
    auto range = subset_font(font.data(), font.size(), req);
    REQUIRE(!range.has_value());
    CHECK(range.error() == ErrorCode::OutOfRange);
}

TEST_CASE("subset_font: SVG 表子集重映射 glyph<id> 与引用闭包") {
    const std::string doc =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">"
        "<defs>"
        "<linearGradient id=\"gradA\"><stop offset=\"0\" stop-color=\"#ff0000\"/></linearGradient>"
        "<linearGradient id=\"gradB\"><stop offset=\"0\" stop-color=\"#00ff00\"/></linearGradient>"
        "<linearGradient id=\"unused\"><stop offset=\"0\" stop-color=\"#0000ff\"/></linearGradient>"
        "</defs>"
        "<g id=\"glyph1\"><rect x=\"0\" y=\"0\" width=\"100\" height=\"100\" fill=\"url(#gradA)\"/>"
        "<use href=\"#glyph2\"/></g>"
        "<g id=\"glyph2\"><rect x=\"0\" y=\"0\" width=\"100\" height=\"100\" fill=\"url(#gradB)\"/></g>"
        "<script>alert(1)</script>"
        "</svg>";
    auto tables = base_tables();
    tables.push_back(SfntTable{font_tag("SVG "), build_svg_table({{1, 2, doc}})});
    const auto font = write_sfnt(0x00010000u, tables);
    REQUIRE(font.has_value());

    {
        // 保留 U'A'（旧 gid 1）：旧 glyph1 保留，旧 glyph2 被裁。
        SubsetRequest req;
        req.codepoints = {U'A'};
        auto res = subset_font(font->data(), font->size(), req);
        REQUIRE(res.has_value());
        auto reader = pd::SfntReader::open(res->data(), res->size());
        REQUIRE(reader.has_value());
        const auto tbl = reader->table(font_tag("SVG "));
        REQUIRE(tbl.valid());
        const std::string text(tbl.data, tbl.data + tbl.length);
        CHECK(text.find("id=\"glyph1\"") != std::string::npos);
        CHECK(text.find("glyph2") == std::string::npos);
        CHECK(text.find("gradA") != std::string::npos);
        CHECK(text.find("gradB") == std::string::npos);
        CHECK(text.find("unused") == std::string::npos);
        CHECK(text.find("script") == std::string::npos);
        CHECK(text.find("href") == std::string::npos);
    }
    {
        // 保留 U' '（旧 gid 2）：旧 glyph2 重命名为 glyph1。
        SubsetRequest req;
        req.codepoints = {U' '};
        auto res = subset_font(font->data(), font->size(), req);
        REQUIRE(res.has_value());
        auto reader = pd::SfntReader::open(res->data(), res->size());
        REQUIRE(reader.has_value());
        const auto tbl = reader->table(font_tag("SVG "));
        REQUIRE(tbl.valid());
        const std::string text(tbl.data, tbl.data + tbl.length);
        CHECK(text.find("id=\"glyph1\"") != std::string::npos);
        CHECK(text.find("glyph2") == std::string::npos);
        CHECK(text.find("gradB") != std::string::npos);
        CHECK(text.find("gradA") == std::string::npos);
        CHECK(text.find("unused") == std::string::npos);
    }
}

TEST_CASE("subset_font: SVG 无 id 文档保留原样且 gzip 输入规范重建") {
    const std::string doc =
        "<svg viewBox=\"0 0 100 100\"><rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"#00ff00\"/></svg>";
    auto tables = base_tables();
    tables.push_back(SfntTable{font_tag("SVG "), build_svg_table({{1, 1, gzip_stored(doc)}})});
    const auto font = write_sfnt(0x00010000u, tables);
    REQUIRE(font.has_value());
    SubsetRequest req;
    req.codepoints = {U'A'};
    auto res = subset_font(font->data(), font->size(), req);
    REQUIRE(res.has_value());
    auto reader = pd::SfntReader::open(res->data(), res->size());
    REQUIRE(reader.has_value());
    const auto tbl = reader->table(font_tag("SVG "));
    REQUIRE(tbl.valid());
    CHECK(tbl.length >= 24u);
    CHECK(!(tbl.data[0] == 0x1F && tbl.data[1] == 0x8B));  // 输出为规范未压缩表
    const std::string text(tbl.data, tbl.data + tbl.length);
    CHECK(text.find(doc) != std::string::npos);
}
