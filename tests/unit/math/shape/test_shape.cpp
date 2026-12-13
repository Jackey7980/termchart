// test_shape.cpp —— shape 层 12 个头：简化/平滑/弧长/圆角/填充/阴影/布尔/描边/偏移/拟合/等值线/凸包
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/geom/polygon.hpp"
#include "termchart/math/shape/bezier_fit.hpp"
#include "termchart/math/shape/boolean2d.hpp"
#include "termchart/math/shape/contour2d.hpp"
#include "termchart/math/shape/convex2d.hpp"
#include "termchart/math/shape/curve_measure.hpp"
#include "termchart/math/shape/fill_rule.hpp"
#include "termchart/math/shape/hatch.hpp"
#include "termchart/math/shape/polyline_offset.hpp"
#include "termchart/math/shape/polyline_simplify.hpp"
#include "termchart/math/shape/polyline_smooth.hpp"
#include "termchart/math/shape/rounded_rect.hpp"
#include "termchart/math/shape/stroke.hpp"

namespace {

using namespace termchart::math::shape;

std::vector<Vec2> unit_square() {
    return {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
}

}  // namespace

TEST_CASE("shape: Douglas-Peucker 保端点并删掉共线点") {
    const std::vector<Vec2> line{{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}, {3.0, 0.0}};
    const std::vector<Vec2> out = simplify_douglas_peucker(line, 0.001);
    CHECK(out.size() == 2);
    CHECK(out.front().x == doctest::Approx(0.0));
    CHECK(out.back().x == doctest::Approx(3.0));

    // 容差为负按 0 处理，仍只删严格共线点。
    const std::vector<Vec2> bent{{0.0, 0.0}, {1.0, 0.5}, {2.0, 0.0}};
    CHECK(simplify_douglas_peucker(bent, -1.0).size() == 3);
}

TEST_CASE("shape: Visvalingam 删除有效面积最小的内部点") {
    const std::vector<Vec2> line{{0.0, 0.0}, {1.0, 0.01}, {2.0, 0.0}, {3.0, 0.01}, {4.0, 0.0}};
    // 每个内部点的三角形面积 = 0.5 * |(1,0.01)×(1,-0.01)| = 0.01；删掉一个点后
    // 相邻三角形扩大到 0.02，所以阈值 0.02 只能删两个点，0.05 才清空到端点。
    CHECK(simplify_visvalingam(line, 0.001).size() == 5);
    CHECK(simplify_visvalingam(line, 0.02).size() == 3);
    CHECK(simplify_visvalingam(line, 0.05).size() == 2);
}

TEST_CASE("shape: Chaikin 与 Catmull-Rom 的形状约束") {
    const std::vector<Vec2> line{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}};
    const std::vector<Vec2> smooth = chaikin(line, 1, false);
    CHECK(smooth.size() == 6);
    CHECK(smooth.front().x == doctest::Approx(0.0));
    CHECK(smooth.back().y == doctest::Approx(1.0));

    const std::vector<Vec2> sampled = catmull_rom(line, 4, false);
    CHECK(sampled.size() == 1 + 2 * 4);
    CHECK(sampled.back().x == doctest::Approx(1.0));
    CHECK(sampled.back().y == doctest::Approx(1.0));

    // 环不重复首点
    const std::vector<Vec2> ring = chaikin(unit_square(), 1, true);
    CHECK(ring.size() == 8);
}

TEST_CASE("shape: 弧长参数化取点/切线/等距重采样") {
    const std::vector<Vec2> square = unit_square();
    const std::vector<double> cumulative = cumulative_lengths(square);
    CHECK(polyline_length(square) == doctest::Approx(3.0));
    CHECK(cumulative.size() == 4);
    CHECK(cumulative.back() == doctest::Approx(3.0));

    const Vec2 mid = point_at_length(square, cumulative, 1.5);
    CHECK(mid.x == doctest::Approx(1.0));
    CHECK(mid.y == doctest::Approx(0.5));

    const Vec2 tangent = tangent_at_length(square, cumulative, 1.5);
    CHECK(tangent.x == doctest::Approx(0.0));
    CHECK(tangent.y == doctest::Approx(1.0));

    const std::vector<Vec2> even = resample_equal_arc(square, 7);
    CHECK(even.size() == 7);
    CHECK(even.front().x == doctest::Approx(0.0));
    CHECK(even.back().y == doctest::Approx(1.0));
}

TEST_CASE("shape: 圆角矩形与胶囊在包围盒内") {
    const std::vector<Vec2> rr = rounded_rect(Vec2{0.0, 0.0}, 2.0, 1.0, 0.5, 4);
    CHECK(rr.size() == 4 * 4 + 1);
    for (const Vec2& p : rr) {
        CHECK(p.x >= -2.0 - 1e-12);
        CHECK(p.x <= 2.0 + 1e-12);
        CHECK(p.y >= -1.0 - 1e-12);
        CHECK(p.y <= 1.0 + 1e-12);
    }
    const std::vector<Vec2> capsule_ring = capsule(Vec2{-1.0, 0.0}, Vec2{1.0, 0.0}, 0.5, 8);
    CHECK(capsule_ring.size() >= 17);
    for (const Vec2& p : capsule_ring) {
        CHECK(p.x >= -1.5 - 1e-12);
        CHECK(p.x <= 1.5 + 1e-12);
        CHECK(std::abs(p.y) <= 0.5 + 1e-12);
    }
}

TEST_CASE("shape: 填充区间、命中测试与孔洞") {
    std::vector<Vec2> outer = unit_square();
    std::vector<Vec2> hole{{0.25, 0.25}, {0.25, 0.75}, {0.75, 0.75}, {0.75, 0.25}};
    const std::vector<Ring> rings{Ring{outer}, Ring{hole}};
    // 行光栅语义：y∈[0,1) 只有第 0 行（行中心 0.5），孔洞把它切成左右两段。
    const std::vector<FillSpan> spans = fill_spans(rings, FillRule::even_odd);
    CHECK(spans.size() == 2);
    CHECK(spans[0].y == 0);
    CHECK(spans[1].y == 0);
    CHECK(spans[0].x1 == doctest::Approx(0.25));
    CHECK(spans[1].x0 == doctest::Approx(0.75));
    CHECK(spans_area(spans) == doctest::Approx(0.5));  // 1 - 0.5 宽的洞
    CHECK(filled_contains(rings, Vec2{0.1, 0.5}, FillRule::even_odd));
    CHECK(!filled_contains(rings, Vec2{0.5, 0.5}, FillRule::even_odd));
    CHECK(!filled_contains(rings, Vec2{1.5, 0.5}, FillRule::even_odd));

    // 非零规则下，孔洞环方向相反才会挖空；同向环会填满。
    std::vector<Vec2> duplicate = unit_square();
    const std::vector<Ring> same_direction{Ring{outer}, Ring{duplicate}};
    CHECK(filled_contains(same_direction, Vec2{0.5, 0.5}, FillRule::nonzero));
}

TEST_CASE("shape: 阴影线角度与覆盖") {
    // 必须先把顶点存成具名 vector：Ring 是 span，绑定到 unit_square() 的临时量
    // 会在整句结束时悬空（clang+ASAN 报 heap-use-after-free，Apple 上直接读到空环）。
    const std::vector<Vec2> square = unit_square();
    const std::vector<Ring> rings{Ring{square}};
    const std::vector<termchart::math::geom::Segment2> lines = hatch_polygon(rings, 0.0, 0.25);
    CHECK(!lines.empty());
    for (const termchart::math::geom::Segment2& segment : lines) {
        CHECK(segment.a.y == doctest::Approx(segment.b.y));  // 0° 阴影线水平
        CHECK(segment.length() > 0.0);
    }
    const std::vector<termchart::math::geom::Segment2> diagonal =
        hatch_polygon(rings, 0.7853981633974483, 0.25);
    CHECK(!diagonal.empty());
    CHECK(hatch_polygon(rings, 0.0, 0.0).empty());
}

TEST_CASE("shape: 布尔运算满足面积守恒") {
    std::vector<Vec2> a = unit_square();
    std::vector<Vec2> b{{0.5, 0.5}, {1.5, 0.5}, {1.5, 1.5}, {0.5, 1.5}};
    const std::vector<Ring> ra{Ring{a}};
    const std::vector<Ring> rb{Ring{b}};

    const BooleanResult uni = boolean_regions(ra, rb, BooleanOp::unite);
    const BooleanResult inter = boolean_regions(ra, rb, BooleanOp::intersect);
    const BooleanResult diff = boolean_regions(ra, rb, BooleanOp::difference);
    CHECK(uni.ok);
    CHECK(inter.ok);
    CHECK(uni.area == doctest::Approx(1.75).epsilon(1e-12));
    CHECK(inter.area == doctest::Approx(0.25).epsilon(1e-12));
    CHECK(diff.area == doctest::Approx(0.75).epsilon(1e-12));
    CHECK(uni.area + inter.area == doctest::Approx(2.0).epsilon(1e-12));

    CHECK(boolean_contains(ra, rb, Vec2{0.75, 0.75}, BooleanOp::intersect));
    CHECK(!boolean_contains(ra, rb, Vec2{0.25, 0.25}, BooleanOp::intersect));
    CHECK(boolean_contains(ra, rb, Vec2{0.25, 0.25}, BooleanOp::difference));
}

TEST_CASE("shape: 描边与偏移") {
    const std::vector<Vec2> line{{0.0, 0.0}, {4.0, 0.0}};
    StrokeStyle style;
    style.width = 0.5;
    const StrokeRings rings = stroke_polyline(line, style);
    CHECK(rings.size() == 1);  // 一段一个矩形，无拐点无端帽
    CHECK(rings.front().size() == 4);

    style.cap = LineCap::round;
    CHECK(stroke_polyline(line, style).size() == 3);  // 矩形 + 两个圆端帽

    style.dash = 1.0;
    style.gap = 1.0;
    CHECK(stroke_polyline(line, style).size() >= 2);

    const std::vector<Vec2> offset = offset_polyline(line, 0.25, OffsetJoin::miter);
    CHECK(offset.size() == 2);
    CHECK(offset.front().y == doctest::Approx(0.25));
    CHECK(offset.back().y == doctest::Approx(0.25));
}

TEST_CASE("shape: 贝塞尔拟合端点与误差") {
    std::vector<Vec2> samples;
    for (int i = 0; i <= 20; ++i) {
        const double t = static_cast<double>(i) / 20.0;
        samples.push_back(Vec2{t * 2.0, std::sin(t * 3.14159265358979323846)});
    }
    const std::vector<CubicBezier> curves = fit_cubic_chain(samples, 0.01);
    CHECK(!curves.empty());
    CHECK(curves.front().p0.x == doctest::Approx(samples.front().x));
    CHECK(curves.front().p0.y == doctest::Approx(samples.front().y));
    CHECK(curves.back().p3.x == doctest::Approx(samples.back().x));
    CHECK(curves.back().p3.y == doctest::Approx(samples.back().y));

    double worst = 0.0;
    for (const Vec2& p : samples) {
        double nearest = 1e300;
        for (const CubicBezier& curve : curves) {
            for (int k = 0; k <= 32; ++k) {
                const double d = (curve.at(static_cast<double>(k) / 32.0) - p).length();
                if (d < nearest) nearest = d;
            }
        }
        if (nearest > worst) worst = nearest;
    }
    CHECK(worst < 0.05);
}

TEST_CASE("shape: marching squares 提取闭合等值线") {
    const int w = 21;
    const int h = 21;
    std::vector<double> field(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const double dx = x - 10.0;
            const double dy = y - 10.0;
            field[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                  static_cast<std::size_t>(x)] = dx * dx + dy * dy;
        }
    }
    const std::vector<ContourLine> lines = marching_squares(field, w, h, 4.0);
    CHECK(lines.size() == 1);
    CHECK(lines.front().closed);
    CHECK(lines.front().points.size() >= 8);
    for (const Vec2& p : lines.front().points) {
        const double dx = p.x - 10.0;
        const double dy = p.y - 10.0;
        CHECK(std::sqrt(dx * dx + dy * dy) == doctest::Approx(2.0).epsilon(0.05));
    }
    const std::vector<ContourLine> simplified = simplify_contours(lines, 0.1);
    CHECK(simplified.size() == 1);
    CHECK(simplified.front().points.size() <= lines.front().points.size());
}

TEST_CASE("shape: 凸包、最小面积矩形与最小外接圆") {
    const std::vector<Vec2> cloud{{0.0, 0.0}, {2.0, 0.0}, {2.0, 1.0},
                                  {0.0, 1.0}, {1.0, 0.5}, {0.5, 0.25}};
    const std::vector<Vec2> hull = convex_hull_2d(cloud);
    CHECK(hull.size() == 4);
    CHECK(termchart::math::geom::signed_area(hull) > 0.0);  // CCW

    const Obb2 obb = min_area_rect(cloud);
    CHECK(obb.ok);
    CHECK(obb.area() == doctest::Approx(2.0).epsilon(1e-12));

    const Circle2 circle = min_enclosing_circle(cloud);
    CHECK(circle.ok);
    CHECK(circle.radius == doctest::Approx(std::sqrt(1.25)).epsilon(1e-12));
    CHECK(circle.center.x == doctest::Approx(1.0));
    CHECK(circle.center.y == doctest::Approx(0.5));

    CHECK(!min_area_rect(std::vector<Vec2>{}).ok);
}
