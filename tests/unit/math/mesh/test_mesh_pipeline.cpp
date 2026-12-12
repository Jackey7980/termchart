// test_mesh_pipeline.cpp —— 三角网格的简化 / 修复 / 序列化
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/math/mesh/mesh_io.hpp"
#include "termchart/math/mesh/mesh_prim.hpp"
#include "termchart/math/mesh/mesh_repair.hpp"
#include "termchart/math/mesh/mesh_simplify.hpp"

namespace {

using namespace termchart::math::mesh;

/// 顶点坐标是否有限（简化后不该出现 NaN/Inf）。
[[nodiscard]] bool all_finite(const Mesh& mesh) {
    for (const Point3& p : mesh.vertices) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
            if (!std::isfinite(p[axis])) return false;
        }
    }
    return true;
}

/// 索引是否都落在顶点表内、且每个三角形三点互不相同。
[[nodiscard]] bool indices_valid(const Mesh& mesh) {
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
        const std::uint32_t a = mesh.indices[t];
        const std::uint32_t b = mesh.indices[t + 1];
        const std::uint32_t c = mesh.indices[t + 2];
        if (a >= mesh.vertices.size() || b >= mesh.vertices.size() || c >= mesh.vertices.size()) {
            return false;
        }
        if (a == b || b == c || a == c) return false;
    }
    return true;
}

}  // namespace

TEST_CASE("math/mesh/simplify: QEM 降低面数且保持索引合法") {
    const Mesh plane = grid_plane(8, 8);
    REQUIRE(plane.vertices.size() == 81);
    REQUIRE(plane.indices.size() / 3 == 128);

    const SimplifyResult result = simplify_qem(plane, 32);
    CHECK(result.ok);
    CHECK(result.triangles < 128);
    CHECK(result.triangles >= 1);
    CHECK(result.collapsed > 0);
    CHECK(indices_valid(result.mesh));
    CHECK(all_finite(result.mesh));

    // 目标面数比输入还大：不该膨胀
    const SimplifyResult noop = simplify_qem(plane, 4096);
    CHECK(noop.triangles == 128);

    // 空网格 / 索引数不是 3 的倍数：安全失败
    CHECK(!simplify_qem(Mesh{}, 4).ok);

    // 曲面也不能塌成非法结构
    const Mesh sphere = uv_sphere(12, 8, 1.0);
    REQUIRE(sphere.indices.size() > 3);
    const SimplifyResult simplified = simplify_qem(sphere, sphere.indices.size() / 6);
    CHECK(simplified.ok);
    CHECK(simplified.triangles < sphere.indices.size() / 3);
    CHECK(indices_valid(simplified.mesh));
    CHECK(all_finite(simplified.mesh));
}

TEST_CASE("math/mesh/repair: 焊接 / 去重 / 去退化 / 定向 / 压缩") {
    Mesh mesh = grid_plane(2, 2);  // 9 顶点 / 8 三角形
    REQUIRE(mesh.indices.size() / 3 == 8);

    // 把后半段三角形换成"位置上完全相同的新顶点"，焊接后应回到 9 个顶点
    const std::size_t original_triangles = mesh.indices.size() / 3;
    const std::size_t base_vertices = mesh.vertices.size();
    for (std::size_t i = 0; i < base_vertices; ++i) mesh.vertices.push_back(mesh.vertices[i]);
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
        if ((t / 3) % 2 == 0) continue;
        for (std::size_t k = 0; k < 3; ++k) {
            mesh.indices[t + k] += static_cast<std::uint32_t>(base_vertices);
        }
    }
    CHECK(mesh.vertices.size() == base_vertices * 2);
    const std::size_t welded = weld_vertices(mesh, 1e-9);
    CHECK(welded == base_vertices);
    CHECK(mesh.vertices.size() == base_vertices);
    CHECK(mesh.indices.size() / 3 == original_triangles);

    // 重复面：把第一个三角形再追加一次
    const std::array<std::uint32_t, 3> first{mesh.indices[0], mesh.indices[1], mesh.indices[2]};
    mesh.indices.push_back(first[0]);
    mesh.indices.push_back(first[1]);
    mesh.indices.push_back(first[2]);
    CHECK(remove_duplicate_faces(mesh) == 1);
    CHECK(mesh.indices.size() / 3 == original_triangles);

    // 退化面：三点共线（面积 0）
    const std::uint32_t degenerate_start = static_cast<std::uint32_t>(mesh.indices.size());
    mesh.indices.push_back(0);
    mesh.indices.push_back(0);
    mesh.indices.push_back(0);
    CHECK(remove_degenerate_faces(mesh) == 1);
    CHECK(mesh.indices.size() == degenerate_start);

    // 定向：平面网格本身一致，不应有面被翻转；返回翻转数
    CHECK(orient_faces_consistently(mesh) == 0);

    // 压缩：无人引用的顶点被回收
    mesh.vertices.push_back(Point3{5.0, 5.0, 5.0});
    const std::size_t compacted = compact_mesh(mesh);
    CHECK(compacted == 1);
    CHECK(mesh.vertices.size() == base_vertices);
    CHECK(indices_valid(mesh));

    // 一站式修复：干净的平面网格不该被改动（补洞关掉——开放边界的平面上
    // "补洞"会真的把整条外边界补成扇形，那不是修复而是造面）
    Mesh clean = grid_plane(3, 3);
    const std::size_t clean_triangles = clean.indices.size() / 3;
    RepairOptions no_fill;
    no_fill.fill_holes = false;
    const RepairReport report = repair_mesh(clean, no_fill);
    CHECK(report.ok);
    CHECK(report.removed_duplicate == 0);
    CHECK(report.removed_degenerate == 0);
    CHECK(report.filled_holes == 0);
    CHECK(clean.indices.size() / 3 == clean_triangles);
    CHECK(indices_valid(clean));

    // 补洞：在**闭合且干净**的曲面上挖掉一个三角形，缺口是唯一的边界环，补洞能精确补回
    // （开放网格如平面不行——外边界也是边界环，补洞会把整条外边界补成扇形；
    //   球体两极的极点扇形含零面积三角形，修复时会先被当退化面删掉，面数对不上）
    Mesh holed = torus(12, 8);
    const std::size_t holed_triangles = holed.indices.size() / 3;
    const std::size_t middle = (holed_triangles / 2) * 3;
    holed.indices.erase(holed.indices.begin() + static_cast<std::ptrdiff_t>(middle),
                        holed.indices.begin() + static_cast<std::ptrdiff_t>(middle + 3));
    CHECK(holed.indices.size() / 3 == holed_triangles - 1);
    const RepairReport patched = repair_mesh(holed);
    CHECK(patched.ok);
    CHECK(patched.filled_holes == 1);
    CHECK(holed.indices.size() / 3 == holed_triangles);
    CHECK(indices_valid(holed));
}

TEST_CASE("math/mesh/io: OBJ 往返 / 非法输入报错") {
    const Mesh plane = grid_plane(3, 2);
    const std::string text = write_obj(plane);
    CHECK(text.find("v ") != std::string::npos);
    CHECK(text.find("f ") != std::string::npos);

    const MeshLoad loaded = load_obj(text);
    REQUIRE(loaded.ok());
    CHECK(loaded.mesh.vertices.size() == plane.vertices.size());
    CHECK(loaded.mesh.indices.size() == plane.indices.size());
    // 顶点顺序被保留
    for (std::size_t i = 0; i < plane.vertices.size(); ++i) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
            CHECK(std::fabs(loaded.mesh.vertices[i][axis] - plane.vertices[i][axis]) < 1e-6);
        }
    }

    // 面索引是 1 基的：负索引与 0 都应该被拒绝或规范化，至少不能越界
    const MeshLoad bad = load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 9\n");
    CHECK(indices_valid(bad.mesh));

    // 完全不是 OBJ：失败但不抛异常
    const MeshLoad garbage = load_obj("hello world");
    CHECK(garbage.mesh.indices.empty());

    // 空球体往返
    const Mesh sphere = uv_sphere(10, 6, 2.0);
    const MeshLoad sphere_loaded = load_obj(write_obj(sphere));
    REQUIRE(sphere_loaded.ok());
    CHECK(sphere_loaded.mesh.vertices.size() == sphere.vertices.size());
    CHECK(sphere_loaded.mesh.indices.size() == sphere.indices.size());
}
