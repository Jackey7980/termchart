// test_font_backend_p0.cpp —— P0 底座：sfnt_reader / 多 face / 格式无关门面
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::LoadOptions;
using termchart::font::parse::detail::SfntReader;
using termchart::testing::build_font;

std::uint16_t rd16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}

std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) | (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) | static_cast<std::uint32_t>(v[at + 3]);
}

void wr16(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 8);
    v[at + 1] = static_cast<std::uint8_t>(x);
}

void wr32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 24);
    v[at + 1] = static_cast<std::uint8_t>(x >> 16);
    v[at + 2] = static_cast<std::uint8_t>(x >> 8);
    v[at + 3] = static_cast<std::uint8_t>(x);
}

void set_upem(std::vector<std::uint8_t>& sfnt, std::uint16_t upem) {
    const std::uint16_t n = rd16(sfnt, 4);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t entry = 12u + 16u * static_cast<std::size_t>(i);
        if (rd32(sfnt, entry) == 0x68656164u /* head */) {
            wr16(sfnt, rd32(sfnt, entry + 8) + 18, upem);
            return;
        }
    }
}

void append_face(std::vector<std::uint8_t>& out, std::vector<std::uint8_t> sfnt) {
    const std::uint32_t base = static_cast<std::uint32_t>(out.size());
    const std::uint16_t n = rd16(sfnt, 4);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t entry = 12u + 16u * static_cast<std::size_t>(i);
        wr32(sfnt, entry + 8, rd32(sfnt, entry + 8) + base);
    }
    out.insert(out.end(), sfnt.begin(), sfnt.end());
}

std::vector<std::uint8_t> build_ttc() {
    std::vector<std::uint8_t> face0 = build_font();
    std::vector<std::uint8_t> face1 = build_font();
    set_upem(face1, 2048);
    std::vector<std::uint8_t> out;
    termchart::testing::put_u32(out, 0x74746366u /* ttcf */);
    termchart::testing::put_u32(out, 0x00010000u);
    termchart::testing::put_u32(out, 2);
    termchart::testing::put_u32(out, 20);
    termchart::testing::put_u32(out, static_cast<std::uint32_t>(20 + face0.size()));
    append_face(out, std::move(face0));
    append_face(out, std::move(face1));
    return out;
}

}  // namespace

TEST_CASE("font/p0: TTC 多 face 按 face_index 加载，identity 隔离") {
    const auto ttc = build_ttc();
    CHECK(SfntReader::face_count(ttc.data(), ttc.size()) == 2);

    const auto f0 = FontFace::from_memory(ttc.data(), ttc.size(), LoadOptions{0, {}});
    const auto f1 = FontFace::from_memory(ttc.data(), ttc.size(), LoadOptions{1, {}});
    REQUIRE(f0.has_value());
    REQUIRE(f1.has_value());
    CHECK(f0->valid());
    CHECK(f1->valid());
    CHECK(f0->units_per_em() == doctest::Approx(1000.0));
    CHECK(f1->units_per_em() == doctest::Approx(2048.0));
    CHECK(f0->identity() != f1->identity());
    CHECK(f0->glyph_index(U'A') == 1);
    CHECK(f1->glyph_index(U'A') == 1);

    const auto bad = FontFace::from_memory(ttc.data(), ttc.size(), LoadOptions{2, {}});
    REQUIRE_FALSE(bad.has_value());
    CHECK(bad.error() == ErrorCode::OutOfRange);
}

TEST_CASE("font/p0: SfntReader 重建独立 sfnt 后可再次加载") {
    const auto ttc = build_ttc();
    auto reader = SfntReader::open(ttc.data(), ttc.size(), 1);
    REQUIRE(reader.has_value());
    CHECK(reader->units_per_em() == doctest::Approx(2048.0));
    CHECK(reader->glyph_count() == 3);
    CHECK(reader->glyph_index(U'A') == 1);
    CHECK(reader->advance_units(1) == 600);
    CHECK(reader->has(0x676C7966u /* glyf */));
    CHECK_FALSE(reader->has(0x43464620u /* CFF  */));

    auto rebuilt = reader->rebuild_sfnt();
    REQUIRE(rebuilt.has_value());
    const auto face = FontFace::from_memory(rebuilt->data(), rebuilt->size());
    REQUIRE(face.has_value());
    CHECK(face->units_per_em() == doctest::Approx(2048.0));
    CHECK(face->glyph_index(U'A') == 1);
}

TEST_CASE("font/p0: 格式无关门面 API 与嗅探错误语义") {
    const auto sfnt = build_font();
    const auto face = FontFace::from_memory(sfnt.data(), sfnt.size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "ttf");

    const auto bitmap = face->glyph(U'A', 16.0);
    REQUIRE(bitmap.has_value());
    CHECK(bitmap->bitmap.width() == bitmap->bitmap.height());
    const auto outline = face->glyph_outline(U'A', 16.0);
    REQUIRE(outline.has_value());
    CHECK_FALSE(outline->contours.empty());
    CHECK(face->metrics(16.0).line_height() > 0.0);
    CHECK(face->ttf().valid());  // 旧旁路仍可用

    const std::uint8_t garbage[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                    0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10};
    const auto unsupported = FontFace::from_memory(garbage, sizeof(garbage));
    REQUIRE_FALSE(unsupported.has_value());
    CHECK(unsupported.error() == ErrorCode::Unsupported);
    const auto empty = FontFace::from_memory(nullptr, 0);
    REQUIRE_FALSE(empty.has_value());
    CHECK(empty.error() == ErrorCode::InvalidArgument);
}
