// test_spatial3d.cpp —— 3D 投影数学（vec3 / mat4 / camera）确定性单测
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/camera.hpp"
#include "termchart/math/spatial3d/curvature.hpp"
#include "termchart/math/spatial3d/feature.hpp"
#include "termchart/math/spatial3d/hidden_line.hpp"
#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/spatial3d/mesh_spectral.hpp"
#include "termchart/math/spatial3d/point_cloud.hpp"
#include "termchart/math/spatial3d/sample_triangle.hpp"
#include "termchart/math/spatial3d/silhouette.hpp"
#include "termchart/math/spatial3d/triangulate.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace {
using namespace termchart::math::spatial3d;

constexpr double kPi = 3.14159265358979323846;

bool close(double a, double b, double eps = 1e-9) noexcept {
    return std::fabs(a - b) <= eps;
}

TEST_CASE("math/spatial3d/vec3: 基本代数与叉乘") {
    const Vec3 a{1, 2, 3}, b{4, 5, 6};
    CHECK((a + b) == Vec3{5, 7, 9});
    CHECK((a - b) == Vec3{-3, -3, -3});
    CHECK((a * 2) == Vec3{2, 4, 6});
    CHECK(close(a.dot(b), 32.0));                  // 1*4+2*5+3*6
    CHECK((cross(a, b)) == Vec3{-3, 6, -3});
    CHECK(close(a.length(), std::sqrt(14.0)));
    const Vec3 n = a.normalized();
    CHECK(close(n.length(), 1.0));
}

TEST_CASE("math/spatial3d/mat4: 单位阵与平移") {
    const Mat4 I;  // 默认即单位阵
    CHECK(I.transform(Vec3{2, 3, 4}) == Vec3{2, 3, 4});
    const Mat4 T = translate(1, 2, 3);
    CHECK(T.transform(Vec3{0, 0, 0}) == Vec3{1, 2, 3});
    CHECK(T.transform(Vec3{5, 0, 0}) == Vec3{6, 2, 3});
}

TEST_CASE("math/spatial3d/mat4: 缩放与坐标旋转") {
    const Mat4 S = scale(2, 3, 4);
    CHECK(S.transform(Vec3{1, 1, 1}) == Vec3{2, 3, 4});
    const Vec3 rx = rotate_x(kPi / 2).transform(Vec3{0, 1, 0});
    CHECK((close(rx.x, 0.0) && close(rx.y, 0.0) && close(rx.z, 1.0)));
    const Vec3 ry = rotate_y(kPi / 2).transform(Vec3{1, 0, 0});
    CHECK((close(ry.x, 0.0) && close(ry.y, 0.0) && close(ry.z, -1.0)));
}

TEST_CASE("math/spatial3d/mat4: 乘法 = 变换链") {
    const Mat4 C = translate(1, 0, 0) * scale(2, 2, 2);
    // 先缩放后平移：(1,1,1)→(2,2,2)→(3,2,2)
    CHECK(C.transform(Vec3{1, 1, 1}) == Vec3{3, 2, 2});
}

TEST_CASE("math/spatial3d/camera: 原点投影到画布中心且为近处") {
    Camera cam;
    cam.eye = Vec3{0, 0, 5};
    cam.target = Vec3{0, 0, 0};
    cam.up = Vec3{0, 1, 0};
    cam.fovy_deg = 60.0;
    cam.aspect = 1.0;
    cam.near = 0.1;
    cam.far = 100.0;
    const auto p = cam.project(Vec3{0, 0, 0}, 80.0, 40.0);
    REQUIRE(p.visible);
    CHECK(close(p.x, 40.0, 1e-6));
    CHECK(close(p.y, 20.0, 1e-6));
    CHECK((p.depth > 0.0 && p.depth < 0.2));  // 靠近相机
}

TEST_CASE("math/spatial3d/camera: 相机后方点不可见") {
    Camera cam;
    cam.eye = Vec3{0, 0, 5};
    cam.target = Vec3{0, 0, 0};
    const auto p = cam.project(Vec3{0, 0, 10}, 80.0, 40.0);  // 在 eye 背后
    CHECK_FALSE(p.visible);
}

TEST_CASE("math/spatial3d/camera: orbit 放置 eye 于目标上方") {
    Camera cam;
    cam.target = Vec3{1, 2, 3};
    cam.orbit(0.0, 90.0, 5.0);  // 仰角 90° → 正上方
    CHECK(close(cam.eye.x, 1.0, 1e-9));
    CHECK(close(cam.eye.z, 3.0, 1e-9));
    CHECK(cam.eye.y > 3.0);  // 高于目标
}

// ---------------- 3.9 曲率 / 特征线 / 轮廓 / 隐藏线 / 谱 / 点云 ----------------

// 单位球（经纬网格，绕序朝外）。极点附近的退化三角形会被下游跳过。
Mesh3 unit_sphere(int seg, int rings) {
    Mesh3 m;
    for (int i = 0; i <= rings; ++i) {
        const double theta = kPi * static_cast<double>(i) / static_cast<double>(rings);
        const double st = std::sin(theta), ct = std::cos(theta);
        for (int j = 0; j < seg; ++j) {
            const double phi = 2.0 * kPi * static_cast<double>(j) / static_cast<double>(seg);
            m.positions.push_back(Vec3{st * std::cos(phi), st * std::sin(phi), ct});
        }
    }
    const auto at = [seg](int i, int j) {
        return static_cast<std::uint32_t>(i * seg + (j % seg));
    };
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < seg; ++j) {
            m.add_triangle(at(i, j), at(i + 1, j), at(i + 1, j + 1));
            m.add_triangle(at(i, j), at(i + 1, j + 1), at(i, j + 1));
        }
    }
    return m;
}

// 立方体（每面 2 三角形，绕序统一朝外）。
Mesh3 unit_cube() {
    Mesh3 m;
    const double h = 0.5;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            for (int sz = -1; sz <= 1; sz += 2) {
                m.positions.push_back(Vec3{sx * h, sy * h, sz * h});
            }
        }
    }
    const auto id = [](int sx, int sy, int sz) {
        return static_cast<std::uint32_t>(((sx > 0) ? 4 : 0) + ((sy > 0) ? 2 : 0) + ((sz > 0) ? 1 : 0));
    };
    for (int s = -1; s <= 1; s += 2) {
        m.add_triangle(id(s, -1, -1), id(s, 1, -1), id(s, 1, 1));
        m.add_triangle(id(s, -1, -1), id(s, 1, 1), id(s, -1, 1));
        m.add_triangle(id(-1, s, -1), id(-1, s, 1), id(1, s, 1));
        m.add_triangle(id(-1, s, -1), id(1, s, 1), id(1, s, -1));
        m.add_triangle(id(-1, -1, s), id(1, -1, s), id(1, 1, s));
        m.add_triangle(id(-1, -1, s), id(1, 1, s), id(-1, 1, s));
    }
    for (std::size_t t = 0; t < m.indices.size() / 3; ++t) {
        const Vec3& p0 = m.positions[m.indices[t * 3 + 0]];
        const Vec3& p1 = m.positions[m.indices[t * 3 + 1]];
        const Vec3& p2 = m.positions[m.indices[t * 3 + 2]];
        const Vec3 n = cross(p1 - p0, p2 - p0);
        const Vec3 c{(p0.x + p1.x + p2.x) / 3.0, (p0.y + p1.y + p2.y) / 3.0,
                     (p0.z + p1.z + p2.z) / 3.0};
        if (n.dot(c) < 0.0) std::swap(m.indices[t * 3 + 1], m.indices[t * 3 + 2]);
    }
    return m;
}

TEST_CASE("math/spatial3d/curvature: 单位球 H≈-1、K≈+1") {
    const Mesh3 sphere = unit_sphere(24, 16);
    const CurvatureField f = mesh_curvature(sphere);
    REQUIRE(f.size() == sphere.positions.size());

    // 只统计中纬，避开极点退化三角形。
    double sum_h = 0.0, sum_k = 0.0;
    int count = 0;
    for (std::size_t v = 0; v < sphere.positions.size(); ++v) {
        if (std::fabs(sphere.positions[v].z) < 0.5) {
            sum_h += f.mean[v];
            sum_k += f.gaussian[v];
            ++count;
        }
    }
    REQUIRE(count > 0);
    const double h = sum_h / static_cast<double>(count);
    const double k = sum_k / static_cast<double>(count);
    // 法线朝外时凸面 H 为负（Meyer 约定），高斯曲率恒正。
    CHECK(close(h, -1.0, 0.15));
    CHECK(close(k, 1.0, 0.30));
}

TEST_CASE("math/spatial3d/feature+silhouette: 立方体 12 锐边 / 4 轮廓棱") {
    const Mesh3 cube = unit_cube();
    const FeatureEdges fe = detect_features(cube, 45.0);
    CHECK(fe.sharp.size() == 12);  // 90° 二面角，覆盖全部 12 条棱
    CHECK(fe.boundary.empty());    // 闭合网格无边界边

    const CurvatureField f = mesh_curvature(cube);
    const FeatureEdges with_curv = detect_features(cube, 45.0, &f);
    CHECK((with_curv.ridge.size() + with_curv.valley.size()) > 0);

    // 正视（view_dir 从观察者指向场景）：只有 -z 面的 4 条棱是轮廓。
    CHECK(silhouette_edges(cube, Vec3{0.0, 0.0, 1.0}).size() == 4);
    CHECK(silhouette_edges_perspective(cube, Vec3{0.0, 0.0, 5.0}).size() == 4);
    CHECK_FALSE(silhouette_edges_smooth(cube, Vec3{0.0, 0.0, 1.0}, cube.vertex_normals()).empty());
}

TEST_CASE("math/spatial3d/hidden_line: 被遮挡的横线断成两段") {
    DepthGrid grid(20, 1, std::numeric_limits<double>::infinity());
    grid.set(10, 0, 0.5);
    const std::vector<DepthSegment> segs{{Vec3{0.0, 0.0, 1.0}, Vec3{19.0, 0.0, 1.0}}};
    const std::vector<ScreenSegment> vis = hidden_line_visible(grid, segs);
    CHECK(vis.size() == 2);
    double covered = 0.0;
    for (const ScreenSegment& s : vis) covered += std::fabs(s.b.x - s.a.x) + 1.0;
    CHECK(covered <= 19.0);  // 遮挡格不进入可见长度
}

TEST_CASE("math/spatial3d/mesh_spectral: 模态升序、单位长、正交于常数向量") {
    Mesh3 ring;
    for (int i = 0; i < 8; ++i) {
        const double a = 2.0 * kPi * static_cast<double>(i) / 8.0;
        ring.positions.push_back(Vec3{std::cos(a), std::sin(a), 0.0});
    }
    ring.positions.push_back(Vec3{0.0, 0.0, 0.0});  // 中心轮毂
    for (int i = 0; i < 8; ++i) {
        ring.add_triangle(static_cast<std::uint32_t>(i), static_cast<std::uint32_t>((i + 1) % 8), 8u);
    }

    const SpectralModes sm = laplacian_eigenmodes(ring, 3, 2000, 1e-10);
    REQUIRE(sm.mode_count() == 3);
    REQUIRE(sm.eigenvalues.size() == 3);
    for (std::size_t i = 1; i < sm.eigenvalues.size(); ++i) {
        CHECK(sm.eigenvalues[i] >= sm.eigenvalues[i - 1] - 1e-9);
    }
    CHECK(sm.eigenvalues[0] > 1e-9);  // 第一个是非平凡模态（常数向量已 deflate 掉）
    for (const auto& mode : sm.modes) {
        double norm = 0.0, sum = 0.0;
        for (double v : mode) {
            norm += v * v;
            sum += v;
        }
        CHECK(close(norm, 1.0, 1e-6));
        CHECK(close(sum, 0.0, 1e-6));
    }
    const std::vector<int> labels = spectral_cluster(sm, 4, 2);
    CHECK(labels.size() == ring.positions.size());
}

TEST_CASE("math/spatial3d/point_cloud: 法线 / 下采样 / 离群 / ICP") {
    std::vector<Vec3> plane;
    for (int x = 0; x < 5; ++x) {
        for (int y = 0; y < 5; ++y) plane.push_back(Vec3{static_cast<double>(x), static_cast<double>(y), 0.0});
    }
    const std::vector<Vec3> normals = estimate_normals(plane, 8);
    double min_align = 1.0;
    for (const Vec3& n : normals) min_align = std::fmin(min_align, std::fabs(n.dot(Vec3{0.0, 0.0, 1.0})));
    CHECK(min_align > 0.99);  // 平面法线沿 z

    const std::vector<Vec3> mixed{Vec3{0.1, 0.1, 0.1}, Vec3{0.2, 0.1, 0.0}, Vec3{5.0, 5.0, 5.0},
                                  Vec3{5.2, 5.0, 5.0}};
    CHECK(voxel_downsample(mixed, 1.0).size() == 2);

    std::vector<Vec3> cloud;
    for (int i = 0; i < 60; ++i) {
        cloud.push_back(Vec3{static_cast<double>(i % 10) * 0.1, static_cast<double>(i / 10) * 0.1, 0.0});
    }
    cloud.push_back(Vec3{50.0, 50.0, 50.0});
    CHECK(statistical_outlier_remove(cloud, 6, 1.0).size() < cloud.size());

    // ICP：稠密点云 + 小初始错位（算法适用前提），应精确回收旋转角。
    std::vector<Vec3> src;
    std::uint32_t state = 12345u;
    const auto rnd = [&state]() {
        state = state * 1664525u + 1013904223u;
        return static_cast<double>(state >> 8) / 16777216.0;
    };
    for (int i = 0; i < 400; ++i) src.push_back(Vec3{rnd() * 3.0, rnd() * 3.0, rnd() * 0.5});

    const double ang = 0.05;
    const Vec3 t{0.03, -0.02, 0.01};
    std::vector<Vec3> dst;
    for (const Vec3& p : src) {
        dst.push_back(Vec3{std::cos(ang) * p.x - std::sin(ang) * p.y + t.x,
                           std::sin(ang) * p.x + std::cos(ang) * p.y + t.y, p.z + t.z});
    }
    const IcpResult res = icp(src, dst, 60, 1e-9);
    CHECK(res.rms < 1e-4);
    CHECK(close(std::atan2(res.transform.at(1, 0), res.transform.at(0, 0)), ang, 1e-3));
    CHECK((detail::apply_rigid(res.transform, src[7]) - dst[7]).length() < 1e-3);
}

TEST_CASE("math/spatial3d/cross2+triangulate: 有向面积符号与耳切完整性") {
    // 有向面积：逆时针为正、顺时针为负、共线为 0
    CHECK(close(detail::cross2(Vec2{0.0, 0.0}, Vec2{1.0, 0.0}, Vec2{0.0, 1.0}), 1.0));
    CHECK(close(detail::cross2(Vec2{0.0, 0.0}, Vec2{0.0, 1.0}, Vec2{1.0, 0.0}), -1.0));
    CHECK(detail::cross2(Vec2{0.0, 0.0}, Vec2{1.0, 1.0}, Vec2{2.0, 2.0}) == 0.0);

    const auto area_of = [](const std::vector<Vec2>& pts, const std::vector<std::uint32_t>& tris) {
        double sum = 0.0;
        for (std::size_t i = 0; i + 2 < tris.size(); i += 3) {
            sum += detail::cross2(pts[tris[i]], pts[tris[i + 1]], pts[tris[i + 2]]) * 0.5;
        }
        return sum;
    };

    // 凸四边形：n−2 = 2 个三角形，面积和等于 16
    const std::vector<Vec2> square{Vec2{0.0, 0.0}, Vec2{4.0, 0.0}, Vec2{4.0, 4.0}, Vec2{0.0, 4.0}};
    const auto sq = triangulate_polygon(std::span<const Vec2>(square));
    REQUIRE(sq.size() == 6);
    CHECK(close(area_of(square, sq), 16.0));

    // 顺时针输入：内部先统一成 CCW，输出三角形面积仍为正、总和不变
    const std::vector<Vec2> cw(square.rbegin(), square.rend());
    const auto cw_tris = triangulate_polygon(std::span<const Vec2>(cw));
    REQUIRE(cw_tris.size() == 6);
    CHECK(close(area_of(cw, cw_tris), 16.0));

    // 凹多边形（L 形，面积 4 + 3 = 7）：4 个三角形拼满，不越出轮廓
    const std::vector<Vec2> lshape{Vec2{0.0, 0.0}, Vec2{4.0, 0.0}, Vec2{4.0, 1.0},
                                   Vec2{1.0, 1.0}, Vec2{1.0, 4.0}, Vec2{0.0, 4.0}};
    const auto lt = triangulate_polygon(std::span<const Vec2>(lshape));
    REQUIRE(lt.size() == (lshape.size() - 2) * 3);
    CHECK(close(area_of(lshape, lt), 4.0 * 1.0 + 1.0 * 3.0));

    // 带洞：外环 8×8 挖掉 2×2 的洞，面积 64 − 4 = 60；桥接后顶点数 = 4 + 4 + 1（重复桥端）
    const std::vector<Vec2> outer{Vec2{0.0, 0.0}, Vec2{8.0, 0.0}, Vec2{8.0, 8.0}, Vec2{0.0, 8.0}};
    const std::vector<Vec2> hole{Vec2{3.0, 3.0}, Vec2{5.0, 3.0}, Vec2{5.0, 5.0}, Vec2{3.0, 5.0}};
    const std::vector<std::span<const Vec2>> holes{std::span<const Vec2>(hole)};
    const auto wh = triangulate_with_holes(std::span<const Vec2>(outer), holes);
    REQUIRE(wh.size() == (4 + 4 + 1 - 2) * 3);  // 9 个环点 → 7 个三角形
    for (std::uint32_t i : wh) CHECK(i < 9u);   // 下标落在内部合并点表内
}

TEST_CASE("math/spatial3d/sample_triangle: 覆盖像素、重心权重与属性插值自洽") {
    const Vec2 a{0.0, 0.0}, b{10.0, 0.0}, c{0.0, 10.0};
    const auto s = sample_triangle(a, b, c, 12, 12, true);
    CHECK(close(s.area, 50.0));  // 有向面积 = 直角边 10×10 / 2

    CHECK(s.covered(1, 1));        // 像素中心 (1.5,1.5) 在斜边内侧
    CHECK_FALSE(s.covered(11, 11));  // (11.5,11.5) 在三角形外
    CHECK_FALSE(s.covered(-1, 0));   // 越界一律不覆盖

    REQUIRE(!s.pixels.empty());
    const std::size_t covered_count =
        static_cast<std::size_t>(std::count(s.coverage.begin(), s.coverage.end(), static_cast<std::uint8_t>(1)));
    CHECK(covered_count == s.pixels.size());

    // 重心权重：三个权重和为 1、都非负；紧凑表里每个被覆盖像素权重不为 0
    for (std::uint32_t id : s.pixels) {
        const double w0 = s.bary[static_cast<std::size_t>(id) * 3 + 0];
        const double w1 = s.bary[static_cast<std::size_t>(id) * 3 + 1];
        const double w2 = s.bary[static_cast<std::size_t>(id) * 3 + 2];
        CHECK(close(w0 + w1 + w2, 1.0));
        CHECK(w0 >= -1e-9);  // 斜边上的像素中心会落在边界，留浮点余量
        CHECK(w1 >= -1e-9);
        CHECK(w2 >= -1e-9);
    }

    // 线性属性场必须精确复现：a 上取 0、b 上取 1、c 上取 0 → 值就是 px/10
    const std::vector<double> attr = interpolate_attribute(s, 0.0, 1.0, 0.0);
    for (std::uint32_t id : s.pixels) {
        const double px = static_cast<double>(id % static_cast<std::uint32_t>(s.width)) + 0.5;
        CHECK(close(attr[id], px / 10.0, 1e-12));
    }

    // 不给权重缓冲同样能出覆盖表（省内存路径）
    const auto bare = sample_triangle(a, b, c, 12, 12, false);
    CHECK(bare.bary.empty());
    CHECK(bare.pixels.size() == s.pixels.size());

    // 退化三角形：三个点共线，不覆盖任何像素
    const auto degen = sample_triangle(Vec2{0.0, 0.0}, Vec2{1.0, 1.0}, Vec2{2.0, 2.0}, 8, 8, false);
    CHECK(degen.pixels.empty());
}
}  // namespace
