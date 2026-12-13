// test_golden_chart_spatial.cpp —— 88 个 3D/4D 图种的 ANSI 外观快照
//
// 快照由 `python tools/gen_golden.py` 生成；禁止手改。解析回属性再比对，
// 不比 SGR 发送顺序这类无关实现选择。
#include <doctest.h>

#include <string>

#include "golden/golden_runner.hpp"
#include "termchart/backend/snapshot/ansi_backend.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/canvas/scene_renderer.hpp"
#include "unit/chart/spatial3d/fixtures.hpp"
#include "unit/chart/spatial4d/fixtures.hpp"

namespace {

// 栅格类快照的行级容差：投影/着色依赖 libm，arm64 与 x86-64 差 1 ulp 就可能翻格。
// 48x20 画布约 960 个格子，留 16 行（≈1.7%）浮动；整片变色的真回归仍会超限。
constexpr std::size_t kRasterTolerance = 16;

std::string snapshot(const termchart::scene::Scene& scene) {
    termchart::canvas::Canvas canvas(48, 20);
    termchart::canvas::render_scene(scene, canvas);
    termchart::backend::snapshot::AnsiBackend backend;
    return termchart::backend::snapshot::render_snapshot(backend, canvas.to_buffer());
}

}  // namespace

TEST_CASE("golden: 3D 图种与支撑件 57 份 ANSI 快照") {
    for (const auto& f : chart3d_fixture::all()) {
        golden::check_or_update("spatial3d", f.first, snapshot(f.second().scene),
                                kRasterTolerance);
    }
    for (const auto& f : chart3d_fixture::support()) {
        golden::check_or_update("spatial3d", f.first, snapshot(f.second().scene),
                                kRasterTolerance);
    }
}

TEST_CASE("golden: 4D 图种与支撑件 31 份 ANSI 快照") {
    for (const auto& f : chart4d_fixture::all()) {
        golden::check_or_update("spatial4d", f.first, snapshot(f.second().scene),
                                kRasterTolerance);
    }
    for (const auto& f : chart4d_fixture::support()) {
        golden::check_or_update("spatial4d", f.first, snapshot(f.second().scene),
                                kRasterTolerance);
    }
}
