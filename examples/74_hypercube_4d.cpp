// 74_hypercube_4d.cpp —— 4D 超立方体：绕 XW/YZ 平面自转，两阶段投影到终端
//
// 演示 chart/spatial4d + math/spatial4d 的完整 4D→2D 链：
//   math::spatial4d::tesseract4() 给 16 个 4D 顶点（±1,±1,±1,±1）/ 32 条边（4-正则）
//     → Projector4D 两阶段投影（Vec4 --旋转+透视除W--> Vec3 --> 内层 3D 相机 --> 画布）
//     → wire4d 发射成 scene::Scene（边按深度着色 + 顶点方块）
//     → canvas::render_scene 走 braille 光栅器落到画布
//     → app::HeadlessSession::frame() 出**差分增量帧**（首帧全量，之后只重画变化格）
//   共 60 帧，绕 XW 与 YZ 两个旋转平面同时自动旋转。
//
// 与 26_realtime_stream 同属"注入确定时钟"的家族：帧角 = 帧号 × 定步长，视角
// 不依赖真实时间。节流按 stdout 是否 tty 门控（term::Terminal::stdout_is_tty）：
// 真终端上每帧睡 ~40ms 看得见旋转；piped/CI/headless 下不 sleep，输出确定、
// 跑完即退（可整段重定向到文件逐帧复盘）。
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

#include "termchart/api/print.hpp"
#include "termchart/app/headless.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/canvas/scene_renderer.hpp"
#include "termchart/chart/spatial3d/common.hpp"     // chart::spatial3d::make_camera
#include "termchart/chart/spatial3d/projector.hpp"  // chart::spatial3d::Projector3D
#include "termchart/chart/spatial4d/projector.hpp"
#include "termchart/chart/spatial4d/wire.hpp"
#include "termchart/math/vec/vec3.hpp"
#include "termchart/math/spatial4d/camera4.hpp"
#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/polytope4.hpp"  // tesseract4：顶点表 + 边表
#include "termchart/term/terminal.hpp"  // term::Terminal::stdout_is_tty（节流门控）

namespace {
using namespace termchart;

constexpr std::uint32_t kCols = 90;
constexpr std::uint32_t kRows = 34;
constexpr int kFrames = 60;
constexpr double kStepXW = 0.11;  // XW 平面每帧角增量（弧度）
constexpr double kStepYZ = 0.07;  // YZ 平面每帧角增量（弧度）
constexpr int kFrameDelayMs = 40;  // 真终端上的帧间隔（仅 stdout 为 tty 时节流）

}  // namespace

int main() {
    // 几何全部来自 math 层：16 顶点 / 32 边，边长 2（即 ±1 坐标）。
    const math::spatial4d::Polytope4 cube = math::spatial4d::tesseract4();

    // 阶段二：内层 3D 轨道相机（视角固定，半径容得下 4D 投影后的 3D 形体）。
    const math::spatial3d::Camera cam = chart::spatial3d::make_camera(
        static_cast<double>(kCols), static_cast<double>(kRows),
        /*azimuth*/ 30.0, /*elevation*/ 20.0, /*fovy*/ 55.0, math::vec::Vec3{0.0, 0.0, 0.0},
        /*radius*/ 2.2);
    const auto inner = std::make_shared<chart::spatial3d::Projector3D>(cam);

    // 阶段一：4D 相机架在 +W 轴，~60° 视场推焦距。
    math::spatial4d::Camera4 cam4;
    cam4.distance = 3.0;
    cam4.focal = math::spatial4d::focal_from_fov_deg(60.0);

    chart::spatial4d::Wire4dOpts wo;
    wo.cols = static_cast<double>(kCols);
    wo.rows = static_cast<double>(kRows);
    wo.point_size = 0.9;
    wo.draw_vertices = true;

    app::HeadlessSession session(kCols, kRows);  // 差分重绘会话（保留 prev）
    // 仅在真终端上节流：piped/CI/headless 下不 sleep，保持输出确定、跑完即退。
    const bool paced = term::Terminal::stdout_is_tty();
    bool ok = true;

    for (int f = 0; f < kFrames; ++f) {
        // 帧角 = 帧号 × 定步长：确定性，无真实时钟依赖。
        const math::spatial4d::Mat5 rot =
            math::spatial4d::rotate_xw(kStepXW * static_cast<double>(f)) *
            math::spatial4d::rotate_yz(kStepYZ * static_cast<double>(f));

        const chart::spatial4d::Projector4D projector(rot, cam4, inner);
        const scene::Scene sc = chart::spatial4d::wire4d(cube.vertices, cube.edges, wo, projector);

        session.canvas().clear();
        canvas::render_scene(sc, session.canvas());
        const std::string bytes = session.frame();  // 差分增量帧（首帧全量）
        if (!bytes.empty() && api::write_stdout(bytes) != ErrorCode::Ok) {
            ok = false;
        }
        if (paced) {
            (void)api::flush_stdout();  // 先刷出本帧再睡，真终端才看得见旋转
            std::this_thread::sleep_for(std::chrono::milliseconds(kFrameDelayMs));
        }
    }
    (void)api::flush_stdout();

    char tail[160] = {};
    std::snprintf(tail, sizeof(tail),
                  "\nhypercube 4d: %d frames, 16 verts, 32 edges, XW+YZ rotation "
                  "(diff-redraw via HeadlessSession)\n",
                  kFrames);
    if (api::write_stdout(tail) != ErrorCode::Ok) {
        ok = false;
    }
    (void)api::flush_stdout();
    return ok ? 0 : 1;
}
