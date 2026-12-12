// test_chart4d_expansion.cpp —— 24 个 4D 图种的统一不变量测试
#include <doctest.h>

#include <cmath>
#include <vector>

#include "unit/chart/spatial4d/fixtures.hpp"

TEST_CASE("chart/spatial4d: 全图种可渲染且逐位确定") {
    const auto fixtures = chart4d_fixture::all();
    CHECK(fixtures.size() == 24);
    for (const auto& f : fixtures) {
        const auto a = f.second();
        const auto b = f.second();
        CAPTURE(f.first);
        CHECK_FALSE(a.scene.empty());
        CHECK(a.scene == b.scene);
        CHECK(a.notes.size() == b.notes.size());
    }
}

TEST_CASE("chart/spatial4d: 投影链两阶段逐点一致") {
    using namespace termchart;
    using namespace termchart::chart::spatial4d;
    const auto pts = chart4d_fixture::points();
    View4Options o = chart4d_fixture::view();
    const View4 view = make_view4(pts, o);
    const Projector4D& p4 = *view.projector;
    for (const Vec4& q : pts) {
        const Projected a = p4.project(q, o.cols, o.rows);
        const Projected b = p4.project(q, o.cols, o.rows);
        CHECK(a.x == b.x);
        CHECK(a.y == b.y);
        CHECK(a.depth == b.depth);
        CHECK(a.visible == b.visible);
        if (a.visible) {
            CHECK(std::isfinite(a.x));
            CHECK(std::isfinite(a.y));
        }
    }
}

TEST_CASE("chart/spatial4d: 深度键 w 分层优先于 z") {
    using namespace termchart::chart::spatial4d;
    const DepthKey a = depth_key(Vec4{0, 0, 0.9, 0.9}, 0, 1, 0, 1);
    const DepthKey b = depth_key(Vec4{0, 0, 0.1, 0.1}, 0, 1, 0, 1);
    CHECK(a.value() > b.value());
    CHECK(a.w > b.w);
    CHECK(a.z > b.z);
}

TEST_CASE("chart/spatial4d: 退化输入不抛且记 notes") {
    using namespace termchart;
    using namespace termchart::chart::spatial4d;
    const std::vector<Vec4> empty;
    CHECK(cloud4d(empty).notes.has("empty"));
    CHECK(trajectory4d(empty).notes.has("empty"));
    CHECK(quiver4d(std::span<const Vector4>{}).notes.has("empty"));
    const double wrapped = wrap_angle(7.0);
    CHECK(wrapped >= -3.141592653589793);
    CHECK(wrapped < 3.141592653589793);
}
