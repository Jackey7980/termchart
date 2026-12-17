// test_font_woff.cpp —— WOFF 解包与自研 zlib inflate（程序合成夹具）
#include <doctest.h>

#include <cstdint>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "src/font/parse/zlib_inflate.hpp"
#include "unit/font/synthetic_font.hpp"
#include "unit/font/zlib_fixtures.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::detail::zlib_inflate;
using termchart::testing::build_font;
using termchart::testing::put_u16;
using termchart::testing::put_u32;

std::uint32_t be32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

void put_le16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
}

void write32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 24);
    v[at + 1] = static_cast<std::uint8_t>(x >> 16);
    v[at + 2] = static_cast<std::uint8_t>(x >> 8);
    v[at + 3] = static_cast<std::uint8_t>(x);
}

std::uint32_t adler32(const std::vector<std::uint8_t>& src) {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (std::uint8_t v : src) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

std::vector<std::uint8_t> zlib_stored(const std::vector<std::uint8_t>& src) {
    std::vector<std::uint8_t> out{0x78, 0x01};
    std::size_t pos = 0;
    do {
        const std::size_t n = src.size() - pos < 65535 ? src.size() - pos : 65535;
        const bool final_block = pos + n == src.size();
        out.push_back(final_block ? 1 : 0);  // BFINAL=1/0, BTYPE=00, 已字节对齐
        put_le16(out, static_cast<std::uint16_t>(n));
        put_le16(out, static_cast<std::uint16_t>(~static_cast<std::uint16_t>(n)));
        out.insert(out.end(), src.begin() + static_cast<std::ptrdiff_t>(pos),
                   src.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
    } while (pos < src.size());
    put_u32(out, adler32(src));
    return out;
}

std::vector<std::uint8_t> build_woff() {
    const auto sfnt = build_font();
    const std::uint16_t num_tables = static_cast<std::uint16_t>(sfnt[4] << 8 | sfnt[5]);
    std::uint32_t total_sfnt = 12 + 16 * num_tables;
    std::vector<std::uint8_t> tables;
    for (std::uint32_t i = 0; i < num_tables; ++i) {
        const std::size_t entry = 12 + 16 * i;
        const std::uint32_t off = be32(sfnt, entry + 8);
        const std::uint32_t len = be32(sfnt, entry + 12);
        tables.insert(tables.end(), sfnt.begin() + off, sfnt.begin() + off + len);
        while (tables.size() & 3u) tables.push_back(0);
        total_sfnt += (len + 3) & ~3u;
    }
    std::vector<std::uint8_t> out;
    put_u32(out, 0x774F4646u);                    // wOFF
    put_u32(out, be32(sfnt, 0));                  // flavor
    put_u32(out, 44 + 20 * num_tables + static_cast<std::uint32_t>(tables.size()));
    put_u16(out, num_tables);
    put_u16(out, 0);                              // reserved
    put_u32(out, total_sfnt);
    put_u16(out, 1);                              // major
    put_u16(out, 0);                              // minor
    put_u32(out, 0);                              // meta
    put_u32(out, 0);
    put_u32(out, 0);
    put_u32(out, 0);                              // priv
    put_u32(out, 0);
    std::uint32_t offset = 44 + 20 * num_tables;
    for (std::uint32_t i = 0; i < num_tables; ++i) {
        const std::size_t entry = 12 + 16 * i;
        const std::uint32_t len = be32(sfnt, entry + 12);
        out.insert(out.end(), sfnt.begin() + entry, sfnt.begin() + entry + 4);  // tag
        put_u32(out, offset);
        put_u32(out, len);  // compLength == origLength
        put_u32(out, len);
        out.insert(out.end(), sfnt.begin() + entry + 4, sfnt.begin() + entry + 8);  // checksum
        offset += (len + 3) & ~3u;
    }
    out.insert(out.end(), tables.begin(), tables.end());
    return out;
}

}  // namespace

TEST_CASE("font/inflate: stored deflate 块与 Adler-32 校验") {
    const std::vector<std::uint8_t> raw{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    const auto zipped = zlib_stored(raw);
    auto decoded = zlib_inflate(zipped.data(), zipped.size(), 64);
    REQUIRE(decoded.has_value());
    CHECK(*decoded == raw);

    auto bad = zipped;
    bad.back() ^= 0xFF;
    const auto failed = zlib_inflate(bad.data(), bad.size(), 64);
    REQUIRE_FALSE(failed.has_value());
    CHECK(failed.error() == ErrorCode::ParseError);

    const auto limited = zlib_inflate(zipped.data(), zipped.size(), 4);
    REQUIRE_FALSE(limited.has_value());
    CHECK(limited.error() == ErrorCode::ParseError);
}

TEST_CASE("font/woff: 未压缩表容器解包后走既有 TTF 后端") {
    const auto woff = build_woff();
    const auto face = FontFace::from_memory(woff.data(), woff.size());
    REQUIRE(face.has_value());
    CHECK(face->valid());
    CHECK(face->format_name() == "woff");
    CHECK(face->units_per_em() == doctest::Approx(1000.0));
    CHECK(face->glyph_index(U'A') == 1);
    CHECK(face->advance_units(1) == 600);
    CHECK(face->ttf().valid());
}

namespace {

std::uint32_t fnv1a(const std::vector<std::uint8_t>& bytes) {
    std::uint32_t h = 0x811C9DC5u;
    for (std::uint8_t b : bytes) {
        h ^= b;
        h *= 0x01000193u;
    }
    return h;
}

}  // namespace

TEST_CASE("font/inflate: 与 Python zlib 生成的压缩流逐字节对拍") {
    for (const ZlibFixture& fixture : kZlibFixtures) {
        CAPTURE(fixture.name);
        const auto decoded = zlib_inflate(fixture.compressed, fixture.compressed_size,
                                          fixture.raw_size);
        REQUIRE(decoded.has_value());
        CHECK(decoded->size() == fixture.raw_size);
        CHECK(fnv1a(*decoded) == fixture.raw_fnv1a);
    }
}

TEST_CASE("font/inflate: 畸形流返回 Expected 错误且不崩溃") {
    for (const ZlibFixture& fixture : kZlibFixtures) {
        CAPTURE(fixture.name);
        const std::size_t cut = fixture.compressed_size / 2 < 6
                                    ? 6
                                    : fixture.compressed_size / 2;
        const std::vector<std::uint8_t> truncated(fixture.compressed,
                                                  fixture.compressed + cut);
        CHECK_FALSE(zlib_inflate(truncated.data(), truncated.size(), 1u << 20).has_value());
    }

    const std::vector<std::uint8_t> bad_btype{0x78, 0x01, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00};
    const auto invalid_type = zlib_inflate(bad_btype.data(), bad_btype.size(), 1024);
    REQUIRE_FALSE(invalid_type.has_value());
    CHECK(invalid_type.error() == ErrorCode::ParseError);

    const auto bad_distance = zlib_inflate(kZ_bad_distance, sizeof(kZ_bad_distance), 1024);
    REQUIRE_FALSE(bad_distance.has_value());
    CHECK(bad_distance.error() == ErrorCode::ParseError);

    const ZlibFixture& fixture = kZlibFixtures[0];
    const auto over_limit = zlib_inflate(fixture.compressed, fixture.compressed_size,
                                         fixture.raw_size - 1);
    REQUIRE_FALSE(over_limit.has_value());

    for (std::size_t i = 2; i < fixture.compressed_size; ++i) {
        auto mutated = std::vector<std::uint8_t>(fixture.compressed,
                                                 fixture.compressed + fixture.compressed_size);
        mutated[i] ^= 0x5Au;
        const auto result = zlib_inflate(mutated.data(), mutated.size(), 1u << 20);
        if (result) {
            CHECK(result->size() <= (1u << 20));
        } else {
            const ErrorCode err = result.error();
            const bool expected = err == ErrorCode::ParseError || err == ErrorCode::OutOfRange;
            CHECK(expected);
        }
    }
}
