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

std::string snapshot(const termchart::scene::Scene& scene) {
    termchart::canvas::Canvas canvas(48, 20);
    termchart::canvas::render_scene(scene, canvas);
    termchart::backend::snapshot::AnsiBackend backend;
    return termchart::backend::snapshot::render_snapshot(backend, canvas.to_buffer());
}

}  // namespace

TEST_CASE("golden: 3D 图种与支撑件 57 份 ANSI 快照") {
    for (const auto& f : chart3d_fixture::all()) {
        golden::check_or_update("spatial3d", f.first, snapshot(f.second().scene));
    }
    for (const auto& f : chart3d_fixture::support()) {
        golden::check_or_update("spatial3d", f.first, snapshot(f.second().scene));
    }
}

TEST_CASE("golden: 4D 图种与支撑件 31 份 ANSI 快照") {
    for (const auto& f : chart4d_fixture::all()) {
        golden::check_or_update("spatial4d", f.first, snapshot(f.second().scene));
    }
    for (const auto& f : chart4d_fixture::support()) {
        golden::check_or_update("spatial4d", f.first, snapshot(f.second().scene));
    }
}
