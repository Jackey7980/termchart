// test_connector.cpp —— 连线层的三种落笔方式（逐格斜线 / 盲文 / 半块）
#include <doctest.h>

#include <cstdint>
#include <set>
#include <tuple>

#include "termchart/canvas/canvas.hpp"
#include "termchart/canvas/connector.hpp"
#include "termchart/core/point.hpp"
#include "termchart/core/style.hpp"

namespace {

using namespace termchart;
using namespace termchart::canvas;

bool has_cp(const Canvas& canvas, auto predicate) {
    for (std::uint32_t y = 0; y < canvas.height(); ++y) {
        for (std::uint32_t x = 0; x < canvas.width(); ++x) {
            if (predicate(canvas.at(x, y).cp)) {
                return true;
            }
        }
    }
    return false;
}

constexpr bool is_braille(char32_t cp) { return cp >= U'\u2800' && cp <= U'\u28ff'; }
constexpr bool is_half(char32_t cp) { return cp == U'\u2580' || cp == U'\u2584' || cp == U'\u2588'; }
constexpr bool is_diagonal(char32_t cp) { return cp == U'\u2571' || cp == U'\u2572'; }

Canvas draw_diagonal(ConnectorStyle style) {
    Canvas canvas(8, 8);
    ConnectorLayer layer(canvas, style);
    layer.segment(Point{0.0, 0.0}, Point{6.0, 6.0}, Style{});
    layer.flush();
    return canvas;
}

}  // namespace

TEST_SUITE("canvas/connector") {
    TEST_CASE("glyph 斜段沿用逐格 ╱╲") {
        const Canvas canvas = draw_diagonal(ConnectorStyle::Glyph);
        CHECK(has_cp(canvas, is_diagonal));
        CHECK_FALSE(has_cp(canvas, is_braille));
        CHECK_FALSE(has_cp(canvas, is_half));
    }

    TEST_CASE("braille 斜段落进 2x4 子像素") {
        const Canvas canvas = draw_diagonal(ConnectorStyle::Braille);
        CHECK(has_cp(canvas, is_braille));
        CHECK_FALSE(has_cp(canvas, is_diagonal));
    }

    TEST_CASE("halfblock 斜段落进 1x2 子像素") {
        const Canvas canvas = draw_diagonal(ConnectorStyle::HalfBlock);
        CHECK(has_cp(canvas, is_half));
        CHECK_FALSE(has_cp(canvas, is_diagonal));
    }

    TEST_CASE("轴对齐段在所有模式下仍是 ─/│，不会变成盲文点") {
        for (const ConnectorStyle style : {ConnectorStyle::Glyph, ConnectorStyle::Braille,
                                           ConnectorStyle::HalfBlock}) {
            Canvas canvas(8, 4);
            ConnectorLayer layer(canvas, style);
            layer.segment(Point{0.0, 0.0}, Point{6.0, 0.0}, Style{});
            layer.segment(Point{2.0, 1.0}, Point{2.0, 3.0}, Style{});
            layer.flush();
            CHECK(has_cp(canvas, [](char32_t cp) { return cp == U'\u2500'; }));
            CHECK(has_cp(canvas, [](char32_t cp) { return cp == U'\u2502'; }));
            CHECK_FALSE(has_cp(canvas, is_braille));
            CHECK_FALSE(has_cp(canvas, is_half));
        }
    }

    TEST_CASE("同一层多边共用掩码：交叉格按位或，不被后画的线覆盖") {
        Canvas single(8, 8);
        {
            ConnectorLayer layer(single, ConnectorStyle::Braille);
            layer.segment(Point{0.0, 0.0}, Point{4.0, 4.0}, Style{});
            layer.flush();
        }
        Canvas crossed(8, 8);
        {
            ConnectorLayer layer(crossed, ConnectorStyle::Braille);
            layer.segment(Point{0.0, 0.0}, Point{4.0, 4.0}, Style{});
            layer.segment(Point{4.0, 0.0}, Point{0.0, 4.0}, Style{});
            layer.flush();
        }
        const auto collect = [](const Canvas& c) {
            std::set<std::tuple<int, int, int>> points;
            for (std::uint32_t y = 0; y < c.height(); ++y) {
                for (std::uint32_t x = 0; x < c.width(); ++x) {
                    const char32_t cp = c.at(x, y).cp;
                    if (!is_braille(cp)) {
                        continue;
                    }
                    const std::uint8_t bits = static_cast<std::uint8_t>(cp - U'\u2800');
                    for (int bit = 0; bit < 8; ++bit) {
                        if (bits & (1U << bit)) {
                            points.emplace(x, y, bit);
                        }
                    }
                }
            }
            return points;
        };
        // 两条交叉线覆盖的子像素点严格多于一条线（若后画覆盖同格，点数会少）。
        const auto one = collect(single);
        const auto two = collect(crossed);
        CHECK(two.size() > one.size());
    }
}
