// test_glyph_rasterizer.cpp —— 共享定点光栅器的确定性与 coverage 精度
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/point.hpp"
#include "termchart/core/error.hpp"
#include "src/font/parse/glyph_rasterizer.hpp"

namespace {

using termchart::ErrorCode;
using termchart::Point;
using termchart::font::parse::detail::rasterize_contours;

std::vector<std::vector<Point>> rectangle(double right, double bottom) {
    return {{{0.0, 0.0}, {right, 0.0}, {right, bottom}, {0.0, bottom}}};
}

}  // namespace

TEST_CASE("font/rasterizer: 同轮廓重复栅格化逐字节一致") {
    const auto contours = rectangle(3.5, 3.0);
    const auto a = rasterize_contours(contours, 1.0, 4.0);
    const auto b = rasterize_contours(contours, 1.0, 4.0);
    REQUIRE(a.has_value());
    REQUIRE(b.has_value());
    CHECK(a->left == b->left);
    CHECK(a->top == b->top);
    CHECK(a->bitmap.width() == b->bitmap.width());
    CHECK(a->bitmap.height() == b->bitmap.height());
    CHECK(std::equal(a->bitmap.data(), a->bitmap.data() + a->bitmap.size(), b->bitmap.data()));
}

TEST_CASE("font/rasterizer: 16.16 定点下亚像素 coverage 与理论值一致") {
    const auto glyph = rasterize_contours(rectangle(3.5, 3.0), 1.0, 4.0);
    REQUIRE(glyph.has_value());
    CHECK(glyph->left == -1);
    CHECK(glyph->top == -1);
    CHECK(glyph->bitmap.width() == 6);
    CHECK(glyph->bitmap.height() == 5);
    // 像素 (4,3) 覆盖 x∈[3,4]、y∈[2,3]：4x4 采样中 8 个落在矩形内。
    CHECK(glyph->bitmap.at(4, 3, 3) == 127);
    CHECK(glyph->bitmap.at(2, 2, 3) == 255);
    CHECK(glyph->bitmap.at(0, 0, 3) == 0);
    CHECK(glyph->bitmap.at(5, 4, 3) == 0);
}

TEST_CASE("font/rasterizer: 空轮廓与退化尺寸不产生野生位图") {
    const auto empty = rasterize_contours({}, 1.0, 0.0);
    REQUIRE(empty.has_value());
    CHECK(empty->bitmap.empty());
    CHECK(empty->advance_x == 0.0);

    const auto invalid = rasterize_contours(rectangle(1.0, 1.0), 0.0, 1.0);
    REQUIRE_FALSE(invalid.has_value());
    CHECK(invalid.error() == ErrorCode::InvalidArgument);
}
