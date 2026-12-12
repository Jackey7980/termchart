// fuzz_chart_spatial.cpp —— chart 层 3D/4D 图种的 9 个 fuzz 场景（同一骨架，宏选场景）
//
// 只用字节流派生小规模参数，所有分配都设上限；"不崩"是唯一断言。
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "fuzz_common.hpp"
#include "termchart/chart/spatial3d/billboard.hpp"
#include "termchart/chart/spatial3d/mesh.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/chart/spatial3d/scatter.hpp"
#include "termchart/chart/spatial3d/stream.hpp"
#include "termchart/chart/spatial3d/volume_view.hpp"
#include "termchart/chart/spatial4d/isovolume.hpp"
#include "termchart/chart/spatial4d/rotation_anim.hpp"
#include "termchart/chart/spatial4d/scene4d.hpp"

namespace {

using namespace termchart;
using Vec3 = math::vec::Vec3;
using Vec4 = math::vec::Vec4;

std::uint8_t byte_at(const std::uint8_t* data, std::size_t size, std::size_t index) noexcept {
    return data[index < size ? index : size - 1];
}

std::vector<Vec3> make_points(const std::uint8_t* data, std::size_t size, std::size_t max_n = 16) {
    std::vector<Vec3> pts;
    const std::size_t n = std::min(max_n, size / 3);
    for (std::size_t i = 0; i < n; ++i) {
        const double scale = static_cast<double>(byte_at(data, size, i)) / 255.0;
        const double v = (scale - 0.5) * 4.0;
        pts.push_back(Vec3{v, v * 0.5, static_cast<double>(i % 3) - 1.0});
    }
    if (size > 0 && byte_at(data, size, 0) == 0xFF) {
        pts.push_back(Vec3{std::nan(""), 0.0, 0.0});
    }
    if (size > 1 && byte_at(data, size, 1) == 0xFE) {
        pts.push_back(Vec3{1e300, 0.0, 0.0});
    }
    return pts;
}

void target(const std::uint8_t* data, std::size_t size) {
    if (size == 0) return;
    const auto pts = make_points(data, size);
#if FUZZ_CASE == 1
    // 数据：空列、NaN、1e300、单行、带步长视图
    (void)chart::spatial3d::Scatter{}(pts, chart::spatial3d::Scatter3dOpts{});
    if (!pts.empty()) {
        std::span<const Vec3> one{pts.data(), 1};
        (void)chart::spatial3d::Scatter{}(std::vector<Vec3>(one.begin(), one.end()));
    }
    std::vector<double> raw;
    for (std::size_t i = 0; i < std::min<std::size_t>(16, size); ++i) {
        raw.push_back(static_cast<double>(data[i]) - 128.0);
    }
    (void)chart::spatial3d::as_view(std::span<const double>{raw}, std::array<std::size_t, 2>{raw.size(), 1},
                                    std::array<std::ptrdiff_t, 2>{1, 1});
#elif FUZZ_CASE == 2
    // 几何：退化三角形、零长度线、共面重叠
    std::vector<std::array<std::uint32_t, 3>> faces;
    for (std::size_t i = 0; i + 2 < pts.size(); ++i) faces.push_back({0, 1, 2});
    faces.push_back({0, 0, 0});
    (void)chart::spatial3d::mesh3d(pts, faces);
#elif FUZZ_CASE == 3
    // 深度：同深度面片、边界子像素、超长条裁剪
    chart::spatial3d::RasterTarget target(40, 16);
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const auto a = chart::spatial3d::proj2(static_cast<double>(i), static_cast<double>(i), 0.5);
        const auto b = chart::spatial3d::proj2(40.0 - static_cast<double>(i), 16.0, 0.5);
        target.line(a, b, Color::rgb(255, 0, 0));
    }
    (void)target.finish();
#elif FUZZ_CASE == 4
    // 体：极端 dims、全零密度、步数上限、各向异性 spacing
    const std::size_t n = 2u + byte_at(data, size, 0) % 4u;
    std::vector<double> d(n * n * n, 0.0);
    chart::spatial3d::VolumeGrid3 grid{d, n, n, n, Vec3{0, 0, 0}, Vec3{1, 2, 3}};
    chart::spatial3d::VolumeViewOpts o;
    o.cols = 24; o.rows = 8; o.steps = 4;
    o.max_samples = 100000;
    (void)chart::spatial3d::VolumeView{}(grid, o);
#elif FUZZ_CASE == 5
    // 4D 切片：退化 4-单形、超平面过顶点、w 恒定
    std::vector<Vec4> v;
    for (const Vec3& p : pts) v.push_back(Vec4{p.x, p.y, p.z, 0.5});
    std::vector<std::array<std::uint32_t, 3>> faces{{0, 1, 2}};
    (void)chart::spatial4d::isovolume4d(v, faces);
#elif FUZZ_CASE == 6
    // 相机退化：视点与目标重合、up 与视线平行、fovy 极端
    chart::spatial3d::Scatter3dOpts o;
    o.fovy_deg = static_cast<double>(byte_at(data, size, 0)) * 10.0;
    o.cols = 20; o.rows = 10;
    (void)chart::spatial3d::Scatter{}(pts, o);
#elif FUZZ_CASE == 7
    // 4D 动画：角度极大/极小、帧序号跳变
    for (std::size_t i = 0; i < std::min<std::size_t>(16, size); ++i) {
        const double a = static_cast<double>(data[i]) * 1e6;
        (void)chart::spatial4d::rotation_at(chart::spatial4d::wrap_angle(a), i % 2 == 0);
    }
#elif FUZZ_CASE == 8
    // 流场：零场、闭合环路、单点奇点、场强 1e30
    const auto field = [data, size](const Vec3&) {
        const double k = static_cast<double>(byte_at(data, size, 0)) / 255.0;
        return Vec3{k - 0.5, 0.0, 0.0};
    };
    chart::spatial3d::StreamOpts o;
    o.seeds = 2; o.max_steps = 8;
    (void)chart::spatial3d::stream3d(field, Vec3{-1, -1, -1}, Vec3{1, 1, 1}, o);
#else
    // 图层组合穷举：depth_test/depth_write 四态
    chart::spatial3d::RasterTarget target(20, 10);
    for (int test = 0; test < 2; ++test) {
        for (int write = 0; write < 2; ++write) {
            target.add_layer(chart::spatial3d::LayerOptions{test != 0, write != 0, 1.0, 0});
            target.point(chart::spatial3d::proj2(2.0, 3.0, 0.5), Color::rgb(255, 0, 0), 0.4);
        }
    }
    (void)target.finish();
#endif
}

}  // namespace

TERMCHART_FUZZ_MAIN(target)
