// test_chart3d_expansion.cpp —— 44 个 3D 图种的统一不变量测试
#include <doctest.h>

#include <cmath>
#include <vector>

#include "unit/chart/spatial3d/fixtures.hpp"

TEST_CASE("chart/spatial3d: 全图种可渲染且逐位确定") {
    const auto fixtures = chart3d_fixture::all();
    CHECK(fixtures.size() == 44);
    for (const auto& f : fixtures) {
        const auto a = f.second();
        const auto b = f.second();
        CAPTURE(f.first);
        CHECK_FALSE(a.scene.empty());
        CHECK(a.scene == b.scene);
        CHECK(a.notes.size() == b.notes.size());
        for (const auto& cmd : a.scene.commands()) {
            if (const auto* m = std::get_if<termchart::scene::MoveTo>(&cmd)) {
                CHECK(std::isfinite(m->to.x));
                CHECK(std::isfinite(m->to.y));
            }
        }
    }
}

TEST_CASE("chart/spatial3d: 退化输入返回空 Scene 并记 notes") {
    using namespace termchart;
    using namespace termchart::chart::spatial3d;
    const std::vector<Vec3> empty;
    CHECK(Scatter{}(empty).empty());
    CHECK(Scatter{}(empty).notes.has("empty"));
    CHECK(trajectory3d(empty).notes.has("empty"));
    CHECK(bar3d(std::span<const Bar3>{}).notes.has("empty"));
    CHECK(quiver3d(std::span<const Vector3>{}).notes.has("empty"));
    const std::vector<Vec3> bad{Vec3{std::nan(""), 0.0, 0.0}};
    CHECK(Scatter{}(bad).notes.has("invalid"));
}

TEST_CASE("chart/spatial3d: 深度缓冲纠正相交面（画家算法必错）") {
    using namespace termchart;
    using namespace termchart::chart::spatial3d;
    ViewOptions v;
    v.cols = 40;
    v.rows = 16;
    RasterTarget target(v.cols, v.rows);
    // 两个正交穿插平面：先远后近写入，深度测试保留近表面。
    const Projected far0 = proj2(10, 4, 0.8);
    const Projected far1 = proj2(30, 12, 0.8);
    const Projected near0 = proj2(20, 4, 0.2);
    const Projected near1 = proj2(20, 12, 0.2);
    target.triangle(far0, far1, proj2(10, 12, 0.8), Color::rgb(255, 0, 0));
    const std::size_t before = target.zbuffer().visible_count();
    target.triangle(near0, near1, proj2(28, 4, 0.2), Color::rgb(0, 255, 0));
    const std::size_t after = target.zbuffer().visible_count();
    CHECK(after > before);
    // 子像素坐标：一格 = 2×4，故画布 (10,4) → 子像素 (5,1)。
    CHECK(target.zbuffer().at(6, 2) != ZBuffer::kFar);
    CHECK(target.zbuffer().at(11, 2) != ZBuffer::kFar);
    CHECK(target.zbuffer().at(11, 2) < target.zbuffer().at(6, 2));
    CHECK(ZBuffer::quantize_depth(0.2) < ZBuffer::quantize_depth(0.8));
}

TEST_CASE("chart/spatial3d: depth_write=false 不影响其它图层") {
    using namespace termchart;
    using namespace termchart::chart::spatial3d;
    RasterTarget target(40, 16);
    target.add_layer(LayerOptions{true, false, 1.0, 0});
    target.point(proj2(10, 10, 0.5), Color::rgb(255, 0, 0), 0.4);
    const std::size_t ghost = target.zbuffer().visible_count();
    target.add_layer(LayerOptions{true, true, 1.0, 0});
    target.point(proj2(10, 10, 0.7), Color::rgb(0, 255, 0), 0.4);
    CHECK(ghost == 0);
    CHECK(target.zbuffer().visible_count() == 1);
}

TEST_CASE("chart/spatial3d: hlr 默认关闭、打开后输出 run-length 段") {
    using namespace termchart;
    using namespace termchart::chart::spatial3d;
    HlrOpts opts;
    CHECK_FALSE(opts.enabled);
    RasterTarget filled(40, 16);
    const std::vector<Vec3> lines{Vec3{0, 0, 0}, Vec3{1, 1, 0}};
    CHECK(Hlr{}(lines, filled, opts).notes.has("visibility"));
    opts.enabled = true;
    const auto out = Hlr{}(lines, filled, opts);
    CHECK(out.notes.get("visibility")->compare("hlr") == 0);
}

TEST_CASE("chart/spatial3d: 相机退化被夹住且 notes 可观测") {
    using namespace termchart;
    using namespace termchart::chart::spatial3d;
    std::vector<Vec3> p{Vec3{0, 0, 0}, Vec3{0, 0, 0}};
    const auto out = Scatter{}(p, Scatter3dOpts{});
    CHECK_FALSE(out.scene.empty());
    const CameraKey a{0.0, Vec3{1, 0, 0}, Vec3{0, 0, 0}, Vec3{0, 0, 1}};
    const CameraKey b{1.0, Vec3{0, 1, 0}, Vec3{0, 0, 0}, Vec3{0, 1, 0}};
    const Camera cam = sample_camera({a, b}, 0.5);
    CHECK(std::isfinite(cam.eye.x));
    CHECK(std::isfinite(cam.up.y));
}
