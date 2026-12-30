// test_sfnt_writer_transform.cpp —— L06 字体写侧：sfnt/TTC 打包（sfnt_writer）
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "unit/font/synthetic_font.hpp"
#include "unit/font/transform_fixture.hpp"

namespace {

namespace pd = termchart::font::parse::detail;

using termchart::ErrorCode;
using termchart::font::transform::SfntFace;
using termchart::font::transform::SfntTable;
using termchart::font::transform::SfntWriteOptions;
using termchart::font::transform::font_tag;
using termchart::font::transform::normalize_sfnt;
using termchart::font::transform::read_tables;
using termchart::font::transform::validate_font;
using termchart::font::transform::write_sfnt;
using termchart::font::transform::write_ttc;
using termchart::testing::append_required_tables;
using termchart::testing::build_font;

constexpr std::uint32_t kTagOtto = 0x4F54544Fu;

std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

std::uint32_t sum32(const std::vector<std::uint8_t>& v, std::size_t len) {
    std::uint32_t sum = 0;
    std::size_t p = 0;
    while (p + 4 <= len) {
        sum += rd32(v, p);
        p += 4;
    }
    if (p < len) {
        std::uint32_t tail = 0;
        for (std::size_t i = 0; p + i < len; ++i) {
            tail |= static_cast<std::uint32_t>(v[p + i]) << (24 - 8 * i);
        }
        sum += tail;
    }
    return sum;
}

std::vector<SfntTable> base_tables() {
    const auto font = build_font();
    auto res = read_tables(font.data(), font.size(), 0);
    REQUIRE(res.has_value());
    auto tables = *res;
    append_required_tables(tables);
    return tables;
}

bool has_table(const std::vector<SfntTable>& tables, std::uint32_t tag) {
    for (const auto& t : tables) {
        if (t.tag == tag) return true;
    }
    return false;
}

const SfntTable* find_table(const std::vector<SfntTable>& tables, std::uint32_t tag) {
    for (const auto& t : tables) {
        if (t.tag == tag) return &t;
    }
    return nullptr;
}

}  // namespace

TEST_CASE("sfnt_writer: write_sfnt 输出目录有序、校验和正确、可被解析") {
    const auto tables = base_tables();
    auto out = write_sfnt(0x00010000u, tables);
    REQUIRE(out.has_value());
    const auto& bytes = *out;

    // 目录 tag 严格升序。
    const std::uint16_t n = static_cast<std::uint16_t>((bytes[4] << 8) | bytes[5]);
    REQUIRE(n == tables.size());
    std::uint32_t prev = 0;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::uint32_t tag = rd32(bytes, 12 + 16u * i);
        CHECK(tag > prev);
        prev = tag;
        // 表体 4 字节对齐。
        const std::uint32_t off = rd32(bytes, 12 + 16u * i + 8);
        CHECK(off % 4 == 0);
    }
    // 全字体校验和 = 0xB1B0AFBA。
    CHECK(sum32(bytes, bytes.size()) == 0xB1B0AFBAu);

    // 确定性。
    auto again = write_sfnt(0x00010000u, tables);
    REQUIRE(again.has_value());
    CHECK(*again == bytes);

    // 校验器通过且格式识别正确。
    const auto validation = validate_font(bytes);
    INFO(termchart::font::transform::format_validation(validation));
    CHECK(validation.ok);
    CHECK(validation.format == "TrueType");
    CHECK(validation.face_count == 1);

    // 解析读回语义不变。
    auto reader = pd::SfntReader::open(bytes.data(), bytes.size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->advance_units(0) == 500);
    CHECK(reader->advance_units(1) == 600);
    CHECK(reader->advance_units(2) == 250);
}

TEST_CASE("sfnt_writer: 缺 head / 重复 tag / 空集合报 InvalidArgument") {
    auto tables = base_tables();
    std::vector<SfntTable> no_head;
    for (const auto& t : tables) {
        if (t.tag != font_tag("head")) no_head.push_back(t);
    }
    auto r1 = write_sfnt(0x00010000u, no_head);
    REQUIRE(!r1.has_value());
    CHECK(r1.error() == ErrorCode::InvalidArgument);

    auto dup = tables;
    dup.push_back(tables.front());
    auto r2 = write_sfnt(0x00010000u, dup);
    REQUIRE(!r2.has_value());
    CHECK(r2.error() == ErrorCode::InvalidArgument);

    auto r3 = write_sfnt(0x00010000u, {});
    REQUIRE(!r3.has_value());
    CHECK(r3.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("sfnt_writer: DSIG 默认丢弃，drop_dsig=false 原样保留") {
    auto tables = base_tables();
    std::vector<std::uint8_t> dsig = {0, 0, 0, 1, 0, 0, 0, 0};
    tables.push_back(SfntTable{font_tag("DSIG"), dsig});

    auto dropped = write_sfnt(0x00010000u, tables);
    REQUIRE(dropped.has_value());
    auto rt = read_tables(dropped->data(), dropped->size(), 0);
    REQUIRE(rt.has_value());
    CHECK(!has_table(*rt, font_tag("DSIG")));

    SfntWriteOptions opts;
    opts.drop_dsig = false;
    auto kept = write_sfnt(0x00010000u, tables, opts);
    REQUIRE(kept.has_value());
    auto rt2 = read_tables(kept->data(), kept->size(), 0);
    REQUIRE(rt2.has_value());
    CHECK(has_table(*rt2, font_tag("DSIG")));
    const auto* dsig_out = find_table(*rt2, font_tag("DSIG"));
    REQUIRE(dsig_out != nullptr);
    CHECK(dsig_out->data == dsig);
}

TEST_CASE("sfnt_writer: write_sfnt 保留 OTTO flavor，read_tables 回读表一致") {
    auto tables = base_tables();
    auto out = write_sfnt(kTagOtto, tables);
    REQUIRE(out.has_value());
    CHECK(rd32(*out, 0) == kTagOtto);

    std::uint32_t flavor = 0;
    auto back = read_tables(out->data(), out->size(), 0, &flavor);
    REQUIRE(back.has_value());
    CHECK(flavor == kTagOtto);
    CHECK(back->size() == tables.size());
    for (const auto& t : tables) {
        const auto* b = find_table(*back, t.tag);
        REQUIRE(b != nullptr);
        if (t.tag == font_tag("head")) {
            // write_sfnt 会重算 head.checkSumAdjustment（偏移 8..11），其余字节不变。
            REQUIRE(b->data.size() == t.data.size());
            for (std::size_t i = 0; i < t.data.size(); ++i) {
                if (i >= 8 && i < 12) continue;
                CHECK(b->data[i] == t.data[i]);
            }
        } else {
            CHECK(b->data == t.data);
        }
    }
}

TEST_CASE("sfnt_writer: normalize_sfnt 修复乱序/坏校验和/坏 checkSumAdjustment") {
    const auto tables = base_tables();
    auto out = write_sfnt(0x00010000u, tables);
    REQUIRE(out.has_value());
    auto broken = *out;
    // 破坏第一张表的目录校验和与 head.checkSumAdjustment（head 表体 data 位置）。
    broken[12 + 4] ^= 0xFF;
    // 找 head 表体偏移并改动 checkSumAdjustment（head+8）。
    const std::uint16_t n = static_cast<std::uint16_t>((broken[4] << 8) | broken[5]);
    for (std::uint16_t i = 0; i < n; ++i) {
        if (rd32(broken, 12 + 16u * i) == font_tag("head")) {
            const std::uint32_t off = rd32(broken, 12 + 16u * i + 8);
            broken[off + 8] ^= 0x55;
            break;
        }
    }
    CHECK(!validate_font(broken).ok);

    auto fixed = normalize_sfnt(broken.data(), broken.size());
    REQUIRE(fixed.has_value());
    const auto v = validate_font(*fixed);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);

    auto reader = pd::SfntReader::open(fixed->data(), fixed->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->advance_units(1) == 600);
}

TEST_CASE("sfnt_writer: write_ttc 打包多 face，按 face 独立校验和与访问") {
    const auto tables0 = base_tables();
    auto tables1 = tables0;
    // 第二个 face 的 hmtx 改步进以区分。
    for (auto& t : tables1) {
        if (t.tag == font_tag("hmtx")) {
            t.data[4] = 0x04;  // 'A' 步进 600 -> 1032
            t.data[5] = 0x08;
        }
    }
    std::vector<SfntFace> faces = {{0x00010000u, tables0}, {0x00010000u, tables1}};
    auto ttc = write_ttc(faces);
    REQUIRE(ttc.has_value());
    CHECK(rd32(*ttc, 0) == 0x74746366u);  // 'ttcf'

    const auto v = validate_font(*ttc);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);
    CHECK(v.format == "TTC");
    CHECK(v.face_count == 2);

    auto reader0 = pd::SfntReader::open(ttc->data(), ttc->size(), 0);
    auto reader1 = pd::SfntReader::open(ttc->data(), ttc->size(), 1);
    REQUIRE(reader0.has_value());
    REQUIRE(reader1.has_value());
    CHECK(reader0->advance_units(1) == 600);
    CHECK(reader1->advance_units(1) == 1032);
    CHECK(reader1->glyph_index(U'A') == 1);

    // face_index 越界。
    auto rt = read_tables(ttc->data(), ttc->size(), 2);
    REQUIRE(!rt.has_value());
    CHECK(rt.error() == ErrorCode::OutOfRange);
    auto reader2 = pd::SfntReader::open(ttc->data(), ttc->size(), 2);
    CHECK(!reader2.has_value());

    // 空 faces 报错。
    auto empty = write_ttc({});
    REQUIRE(!empty.has_value());
    CHECK(empty.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("sfnt_writer: TTC 表体共享开关影响体积但语义一致") {
    const auto tables = base_tables();
    std::vector<SfntFace> faces = {{0x00010000u, tables}, {0x00010000u, tables}};
    SfntWriteOptions share;
    share.share_tables = true;
    SfntWriteOptions no_share;
    no_share.share_tables = false;
    auto a = write_ttc(faces, share);
    auto b = write_ttc(faces, no_share);
    REQUIRE(a.has_value());
    REQUIRE(b.has_value());
    CHECK(a->size() < b->size());
    // 两者都通过校验且 face 1 可用。
    CHECK(validate_font(*a).ok);
    CHECK(validate_font(*b).ok);
    auto r = pd::SfntReader::open(b->data(), b->size(), 1);
    REQUIRE(r.has_value());
    CHECK(r->glyph_count() == 3);
}

TEST_CASE("sfnt_writer: normalize_sfnt 支持指定 TTC face") {
    const auto tables = base_tables();
    auto tables1 = tables;
    for (auto& t : tables1) {
        if (t.tag == font_tag("hmtx")) {
            t.data[4] = 0x04;
            t.data[5] = 0x08;
        }
    }
    auto ttc = write_ttc({{0x00010000u, tables}, {0x00010000u, tables1}});
    REQUIRE(ttc.has_value());
    auto face1 = normalize_sfnt(ttc->data(), ttc->size(), 1);
    REQUIRE(face1.has_value());
    CHECK(rd32(*face1, 0) == 0x00010000u);
    const auto v = validate_font(*face1);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);
    CHECK(v.format == "TrueType");
    auto reader = pd::SfntReader::open(face1->data(), face1->size());
    REQUIRE(reader.has_value());
    CHECK(reader->advance_units(1) == 1032);
}
