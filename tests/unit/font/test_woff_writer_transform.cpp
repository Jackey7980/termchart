// test_woff_writer_transform.cpp —— L06 字体写侧：WOFF 1.0 / WOFF2 编码
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/font/parse/brotli_decode.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/transform/brotli_encode.hpp"
#include "src/font/parse/woff2_font.hpp"
#include "src/font/parse/woff_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/woff_writer.hpp"
#include "unit/font/p6_fixture.hpp"
#include "unit/font/synthetic_font.hpp"
#include "unit/font/transform_fixture.hpp"

namespace {

namespace pd = termchart::font::parse::detail;

using termchart::ErrorCode;
using termchart::font::transform::SfntFace;
using termchart::font::transform::SfntTable;
using termchart::font::transform::font_tag;
using termchart::font::transform::read_tables;
using termchart::font::transform::to_woff;
using termchart::font::transform::to_woff2;
using termchart::font::transform::validate_font;
using termchart::font::transform::write_sfnt;
using termchart::font::transform::write_woff;
using termchart::font::transform::write_woff2;
using termchart::font::transform::write_woff2_collection;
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

std::vector<std::uint8_t> valid_font() {
    auto out = write_sfnt(0x00010000u, base_tables());
    REQUIRE(out.has_value());
    return *out;
}

std::uint32_t read_u128(const std::vector<std::uint8_t>& v, std::size_t& pos) {
    std::uint32_t accum = 0;
    for (int i = 0; i < 5; ++i) {
        const std::uint8_t b = v[pos++];
        accum = (accum << 7) | (b & 0x7Fu);
        if ((b & 0x80u) == 0) {
            break;
        }
    }
    return accum;
}

struct Woff2DirEntry {
    std::uint32_t tag = 0;
    std::uint8_t version = 0;
    std::uint32_t orig_length = 0;
    std::uint32_t transform_length = 0;
    bool has_transform_length = false;
};

std::vector<Woff2DirEntry> woff2_directory(const std::vector<std::uint8_t>& data) {
    std::vector<Woff2DirEntry> out;
    REQUIRE(data.size() >= 48);
    const std::size_t n = static_cast<std::size_t>((data[12] << 8) | data[13]);
    std::size_t pos = 48;
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t flag = data[pos++];
        Woff2DirEntry e;
        e.version = static_cast<std::uint8_t>(flag >> 6);
        const std::uint8_t idx = static_cast<std::uint8_t>(flag & 0x3Fu);
        if (idx == 63) {
            e.tag = rd32(data, pos);
            pos += 4;
        } else if (idx == 10) {
            e.tag = font_tag("glyf");
        } else if (idx == 11) {
            e.tag = font_tag("loca");
        } else if (idx == 3) {
            e.tag = font_tag("hmtx");
        } else if (idx == 1) {
            e.tag = font_tag("head");
        } else if (idx == 4) {
            e.tag = font_tag("maxp");
        } else {
            e.tag = 0xFFFFFFFFu;
        }
        e.orig_length = read_u128(data, pos);
        e.has_transform_length = (idx == 10 || idx == 11) && e.version == 0;
        if (e.has_transform_length) {
            e.transform_length = read_u128(data, pos);
        }
        out.push_back(e);
    }
    return out;
}

std::vector<SfntTable> base_tables_from(const std::vector<std::uint8_t>& font) {
    auto res = read_tables(font.data(), font.size(), 0);
    REQUIRE(res.has_value());
    auto tables = *res;
    append_required_tables(tables);
    return tables;
}

}  // namespace

TEST_CASE("woff_writer: WOFF 1.0 写出可被 unwoff 无损解包回等价 sfnt") {
    const auto tables = base_tables();
    auto woff = write_woff(0x00010000u, tables);
    REQUIRE(woff.has_value());
    CHECK(rd32(*woff, 0) == 0x774F4646u);  // 'wOFF'
    CHECK(rd32(*woff, 4) == 0x00010000u);  // flavor
    CHECK(rd32(*woff, 8) == static_cast<std::uint32_t>(woff->size()));

    const auto v = validate_font(*woff);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);
    CHECK(v.format.find("WOFF 1.0") != std::string::npos);

    auto sfnt = pd::unwoff(woff->data(), woff->size());
    REQUIRE(sfnt.has_value());
    auto reader = pd::SfntReader::open(sfnt->data(), sfnt->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->advance_units(1) == 600);
    CHECK(reader->cmap_map().count(0x41u) == 1);

    // 与 write_sfnt 语义等价。
    auto normalized = write_sfnt(0x00010000u, tables);
    REQUIRE(normalized.has_value());
    auto r2 = pd::SfntReader::open(normalized->data(), normalized->size());
    REQUIRE(r2.has_value());
    CHECK(r2->glyph_count() == reader->glyph_count());
    CHECK(r2->advance_units(1) == reader->advance_units(1));

    // 确定性。
    auto again = write_woff(0x00010000u, tables);
    REQUIRE(again.has_value());
    CHECK(*again == *woff);
}

TEST_CASE("woff_writer: WOFF2 写出可被 unwoff2 无损解包回等价 sfnt") {
    const auto tables = base_tables();
    auto woff2 = write_woff2(0x00010000u, tables);
    REQUIRE(woff2.has_value());
    CHECK(rd32(*woff2, 0) == 0x774F4632u);  // 'wOF2'
    CHECK(rd32(*woff2, 4) == 0x00010000u);

    const auto v = validate_font(*woff2);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);
    CHECK(v.format.find("WOFF 2.0") != std::string::npos);

    auto sfnt = pd::unwoff2(woff2->data(), woff2->size());
    REQUIRE(sfnt.has_value());
    auto reader = pd::SfntReader::open(sfnt->data(), sfnt->size());
    REQUIRE(reader.has_value());
    CHECK(reader->glyph_count() == 3);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->advance_units(0) == 500);
    CHECK(reader->advance_units(1) == 600);
    CHECK(reader->advance_units(2) == 250);

    // 确定性。
    auto again = write_woff2(0x00010000u, tables);
    REQUIRE(again.has_value());
    CHECK(*again == *woff2);
}

TEST_CASE("woff_writer: WOFF2 transformVersion 0 编码 glyf/loca 且可被 unwoff2 还原等价轮廓") {
    struct Case {
        std::vector<SfntTable> tables;
        std::vector<std::uint8_t> source;
    };
    std::vector<Case> cases;
    {
        auto tables = base_tables();  // 短 loca + 空字形/简单字形
        auto source = write_sfnt(0x00010000u, tables);
        REQUIRE(source.has_value());
        cases.push_back({tables, *source});
    }
    {
        auto tables = base_tables_from(termchart::testing::build_merge_font_b());  // 长 loca + 复合
        auto source = write_sfnt(0x00010000u, tables);
        REQUIRE(source.has_value());
        cases.push_back({tables, *source});
    }
    for (const Case& c : cases) {
        auto woff2 = write_woff2(0x00010000u, c.tables);
        REQUIRE(woff2.has_value());
        const auto dir = woff2_directory(*woff2);
        std::uint32_t orig_glyf = 0;
        std::uint32_t orig_loca = 0;
        for (const SfntTable& t : c.tables) {
            if (t.tag == font_tag("glyf")) {
                orig_glyf = static_cast<std::uint32_t>(t.data.size());
            }
            if (t.tag == font_tag("loca")) {
                orig_loca = static_cast<std::uint32_t>(t.data.size());
            }
        }
        std::size_t gi = dir.size();
        std::size_t li = dir.size();
        for (std::size_t i = 0; i < dir.size(); ++i) {
            if (dir[i].tag == font_tag("glyf")) gi = i;
            if (dir[i].tag == font_tag("loca")) li = i;
        }
        REQUIRE(gi != dir.size());
        REQUIRE(li != dir.size());
        CHECK(gi + 1 == li);  // 变换版 loca 紧跟 glyf
        CHECK(dir[gi].version == 0);
        CHECK(dir[li].version == 0);
        CHECK(dir[gi].has_transform_length);
        CHECK(dir[li].has_transform_length);
        CHECK(dir[gi].orig_length == orig_glyf);
        CHECK(dir[li].orig_length == orig_loca);
        CHECK(dir[gi].transform_length > 0);
        CHECK(dir[li].transform_length == 0);

        auto decoded = pd::unwoff2(woff2->data(), woff2->size());
        REQUIRE(decoded.has_value());
        auto src_font = termchart::font::parse::TtfFont::load(c.source.data(), c.source.size());
        auto dec_font = termchart::font::parse::TtfFont::load(decoded->data(), decoded->size());
        REQUIRE(src_font.has_value());
        REQUIRE(dec_font.has_value());
        REQUIRE(src_font->glyph_count() == dec_font->glyph_count());
        for (std::uint16_t g = 0; g < src_font->glyph_count(); ++g) {
            const auto oa = src_font->glyph_outline_by_id(g, 1000.0);
            const auto ob = dec_font->glyph_outline_by_id(g, 1000.0);
            REQUIRE(oa.has_value());
            REQUIRE(ob.has_value());
            REQUIRE(oa->contours.size() == ob->contours.size());
            for (std::size_t ci = 0; ci < oa->contours.size(); ++ci) {
                REQUIRE(oa->contours[ci].size() == ob->contours[ci].size());
                for (std::size_t k = 0; k < oa->contours[ci].size(); ++k) {
                    CHECK(oa->contours[ci][k].x == doctest::Approx(ob->contours[ci][k].x));
                    CHECK(oa->contours[ci][k].y == doctest::Approx(ob->contours[ci][k].y));
                }
            }
            CHECK(oa->advance_x == doctest::Approx(ob->advance_x));
        }
        const auto v = validate_font(*woff2);
        INFO(termchart::font::transform::format_validation(v));
        CHECK(v.ok);
    }
}

TEST_CASE("woff_writer: loca 结构不可编码时回退 null transform（version 3）") {
    auto tables = base_tables();
    for (SfntTable& t : tables) {
        if (t.tag == font_tag("loca")) {
            t.data.resize(2);  // 长度不足以描述 numGlyphs+1 个偏移
        }
    }
    auto woff2 = write_woff2(0x00010000u, tables);
    REQUIRE(woff2.has_value());
    const auto dir = woff2_directory(*woff2);
    bool saw_glyf = false;
    bool saw_loca = false;
    for (const Woff2DirEntry& e : dir) {
        if (e.tag == font_tag("glyf")) {
            saw_glyf = true;
            CHECK(e.version == 3);
            CHECK_FALSE(e.has_transform_length);
        }
        if (e.tag == font_tag("loca")) {
            saw_loca = true;
            CHECK(e.version == 3);
            CHECK_FALSE(e.has_transform_length);
        }
    }
    CHECK(saw_glyf);
    CHECK(saw_loca);
}

TEST_CASE("woff_writer: 便捷入口 to_woff / to_woff2 与错误语义") {
    const auto font = valid_font();
    auto w = to_woff(font.data(), font.size());
    auto w2 = to_woff2(font.data(), font.size());
    REQUIRE(w.has_value());
    REQUIRE(w2.has_value());
    CHECK(rd32(*w, 0) == 0x774F4646u);
    CHECK(rd32(*w2, 0) == 0x774F4632u);
    CHECK(validate_font(*w).ok);
    CHECK(validate_font(*w2).ok);

    auto bad1 = to_woff(nullptr, 16);
    REQUIRE(!bad1.has_value());
    CHECK(bad1.error() == ErrorCode::InvalidArgument);

    // 输入长度不足 12 字节：解析层直接判 InvalidArgument。
    auto bad2 = to_woff2(font.data(), 8);
    REQUIRE(!bad2.has_value());
    CHECK(bad2.error() == ErrorCode::InvalidArgument);

    // face_index 越界（单字体）。
    auto bad3 = to_woff(font.data(), font.size(), 1);
    REQUIRE(!bad3.has_value());
    CHECK(bad3.error() == ErrorCode::OutOfRange);
}

TEST_CASE("woff_writer: WOFF2 集合写出可被 unwoff2 解包为多 face") {
    const auto tables0 = base_tables();
    // WOFF2 集合的全局表目录要求 tag 唯一，同 tag 表内容必须一致才能共享；
    // 因此可编码的集合是各 face 共享同一套表。
    std::vector<SfntFace> faces = {{0x00010000u, tables0}, {0x00010000u, tables0}};
    auto coll = write_woff2_collection(faces);
    REQUIRE(coll.has_value());
    CHECK(rd32(*coll, 0) == 0x774F4632u);
    CHECK(rd32(*coll, 4) == 0x74746366u);  // flavor 'ttcf'

    const auto v = validate_font(*coll);
    INFO(termchart::font::transform::format_validation(v));
    CHECK(v.ok);
    CHECK(v.format.find("WOFF 2.0") != std::string::npos);

    auto unpacked = pd::unwoff2(coll->data(), coll->size());
    REQUIRE(unpacked.has_value());
    CHECK(rd32(*unpacked, 0) == 0x74746366u);
    auto r0 = pd::SfntReader::open(unpacked->data(), unpacked->size(), 0);
    auto r1 = pd::SfntReader::open(unpacked->data(), unpacked->size(), 1);
    REQUIRE(r0.has_value());
    REQUIRE(r1.has_value());
    CHECK(r0->advance_units(1) == 600);
    CHECK(r1->advance_units(1) == 600);

    // 集合同样走 glyf/loca 变换版编码；解包后轮廓与源字体一致。
    const auto cdir = woff2_directory(*coll);
    bool saw_glyf = false;
    bool saw_loca = false;
    for (const Woff2DirEntry& e : cdir) {
        if (e.tag == font_tag("glyf")) {
            saw_glyf = true;
            CHECK(e.version == 0);
            CHECK(e.transform_length > 0);
        }
        if (e.tag == font_tag("loca")) {
            saw_loca = true;
            CHECK(e.version == 0);
            CHECK(e.transform_length == 0);
        }
    }
    CHECK(saw_glyf);
    CHECK(saw_loca);
    {
        const auto src = valid_font();
        auto src_font = termchart::font::parse::TtfFont::load(src.data(), src.size());
        auto face_font =
            termchart::font::parse::TtfFont::load(unpacked->data(), unpacked->size(), 0);
        REQUIRE(src_font.has_value());
        REQUIRE(face_font.has_value());
        for (std::uint16_t g = 0; g < src_font->glyph_count(); ++g) {
            const auto oa = src_font->glyph_outline_by_id(g, 1000.0);
            const auto ob = face_font->glyph_outline_by_id(g, 1000.0);
            REQUIRE(oa.has_value());
            REQUIRE(ob.has_value());
            REQUIRE(oa->contours.size() == ob->contours.size());
            for (std::size_t ci = 0; ci < oa->contours.size(); ++ci) {
                REQUIRE(oa->contours[ci].size() == ob->contours[ci].size());
                for (std::size_t k = 0; k < oa->contours[ci].size(); ++k) {
                    CHECK(oa->contours[ci][k].x == doctest::Approx(ob->contours[ci][k].x));
                    CHECK(oa->contours[ci][k].y == doctest::Approx(ob->contours[ci][k].y));
                }
            }
        }
    }

    // 同 tag 异内容无法用唯一的全局目录项表示 → 显式报 Unsupported。
    auto tables1 = tables0;
    for (auto& t : tables1) {
        if (t.tag == font_tag("hmtx")) t.data[2] = 0x02;
    }
    std::vector<SfntFace> mixed = {{0x00010000u, tables0}, {0x00010000u, tables1}};
    auto mixed_coll = write_woff2_collection(mixed);
    REQUIRE(!mixed_coll.has_value());
    CHECK(mixed_coll.error() == ErrorCode::Unsupported);

    auto empty = write_woff2_collection({});
    REQUIRE(!empty.has_value());
    CHECK(empty.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("woff2/brotli: 编码器压缩块可无损往返且显著压缩") {
    namespace bt = termchart::font::transform::detail;
    const std::string pattern = "the quick brown fox jumps over the lazy dog\n";

    std::vector<std::uint8_t> text;
    for (int i = 0; i < 100; ++i) {
        text.insert(text.end(), pattern.begin(), pattern.end());
    }
    const auto enc = bt::brotli_encode(text.data(), text.size());
    CHECK(enc.size() < text.size() / 2);
    auto dec = pd::brotli_decode(enc.data(), enc.size(), text.size() * 4);
    REQUIRE(dec.has_value());
    CHECK(*dec == text);

    // 跨 meta-block 边界（> 64 KiB）
    std::vector<std::uint8_t> big;
    for (int i = 0; i < 4000; ++i) {
        big.insert(big.end(), pattern.begin(), pattern.end());
    }
    REQUIRE(big.size() > 65536);
    const auto enc_big = bt::brotli_encode(big.data(), big.size());
    CHECK(enc_big.size() < big.size() / 4);
    auto dec_big = pd::brotli_decode(enc_big.data(), enc_big.size(), big.size() + 16);
    REQUIRE(dec_big.has_value());
    CHECK(*dec_big == big);
}

TEST_CASE("woff2/brotli: 空输入与不可压缩输入安全回退") {
    namespace bt = termchart::font::transform::detail;
    const auto enc_empty = bt::brotli_encode(nullptr, 0);
    auto dec_empty = pd::brotli_decode(enc_empty.data(), enc_empty.size(), 16);
    REQUIRE(dec_empty.has_value());
    CHECK(dec_empty->empty());

    std::vector<std::uint8_t> noise(4096);
    std::uint32_t state = 0x12345678u;
    for (auto& b : noise) {
        state = state * 1664525u + 1013904223u;
        b = static_cast<std::uint8_t>(state >> 24);
    }
    const auto enc_noise = bt::brotli_encode(noise.data(), noise.size());
    CHECK(enc_noise.size() <= noise.size() + 16);
    auto dec_noise = pd::brotli_decode(enc_noise.data(), enc_noise.size(), noise.size() + 16);
    REQUIRE(dec_noise.has_value());
    CHECK(*dec_noise == noise);
}
