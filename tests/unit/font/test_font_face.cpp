// test_font_face.cpp —— L06 字体门面：UPEM 级度量 + identity
//
// 夹具是 tests/unit/font/synthetic_font.hpp 的程序内合成 sfnt（'A' 方形轮廓、
// ' ' 空轮廓、unitsPerEm=1000、hmtx 500/600/250），几何与度量完全确定，
// 不依赖任何系统字体 —— 否则 CI 上'字体没装'会把断言变成环境探测。
#include <doctest.h>

#include <cstdint>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::testing::build_font;

FontFace make_face() {
    const std::vector<std::uint8_t> bytes = build_font();
    auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    return std::move(*face);
}

}  // namespace

TEST_CASE("font/face: 合成字体的 UPEM 级度量可直接读出") {
    const FontFace face = make_face();
    CHECK(face.valid());
    CHECK(face.units_per_em() == doctest::Approx(1000.0));
    CHECK(face.glyph_count() == 3);

    CHECK(face.glyph_index(U'A') == 1);
    CHECK(face.glyph_index(U' ') == 2);
    CHECK_FALSE(face.has_glyph(U'Z'));       // 合成字体里没有 'Z'
    CHECK(face.glyph_index(U'Z') == 0);      // .notdef

    CHECK(face.advance_units(1) == 600);     // 'A'
    CHECK(face.advance_units(2) == 250);     // ' '
    CHECK(face.advance_units(0) == 500);     // .notdef
}

TEST_CASE("font/face: identity 每次成功加载都递增，空字体为 0") {
    const FontFace first = make_face();
    const FontFace second = make_face();
    CHECK(first.identity() != 0);
    CHECK(second.identity() != 0);
    CHECK(first.identity() != second.identity());  // 缓存键靠它区分实例

    const FontFace empty;
    CHECK_FALSE(empty.valid());
    CHECK(empty.identity() == 0);
    CHECK(empty.units_per_em() == doctest::Approx(0.0));
    CHECK(empty.glyph_index(U'A') == 0);   // 空字体查询不崩
    CHECK(empty.advance_units(1) == 0);
}

TEST_CASE("font/face: 坏字节返回 ParseError 而不是半截字体") {
    // 空缓冲是"调用方传错参数"，不是"字体格式坏"：前者 InvalidArgument，后者 ParseError。
    const std::uint8_t dummy = 0;
    const auto empty_bytes = FontFace::from_memory(&dummy, 0);
    REQUIRE_FALSE(empty_bytes.has_value());
    CHECK(empty_bytes.error() == ErrorCode::InvalidArgument);

    const std::vector<std::uint8_t> garbage{0x00, 0x01, 0x02, 0x03};
    const auto parsed = FontFace::from_memory(garbage.data(), garbage.size());
    REQUIRE_FALSE(parsed.has_value());
    CHECK(parsed.error() == ErrorCode::ParseError);
}
