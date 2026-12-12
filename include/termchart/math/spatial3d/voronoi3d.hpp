// voronoi3d.hpp —— Voronoi 单元（Delaunay 的对偶，header-only）
//
// 严格来说 Voronoi 单元是"到本 site 比到任何其他 site 都近的点集"，是一个凸
// 多面体。本实现只取它在 Delaunay 上的**对偶骨架**：site 的单元顶点 = 与该
// site 相邻的四面体的外心。这足以支撑"Voronoi 中心点标注/邻接关系/最近邻
// 可视化"，但**不是**裁剪好的凸多面体（那需要逐半空间裁剪，见文件末尾说明）。
//
// 取这个口径的理由很实在：终端图表里 Voronoi 的用法基本是"画格心 + 画相邻
// 连线"，没人要真的看到凸多面体的每个面；裁成多面体多出来的代码量与运行时间
// 换不到可见收益。真需要凸多面体时，用 hyperplane/site 平面集合自己做裁剪。
#ifndef TERMCHART_MATH_SPATIAL3D_VORONOI3D_HPP
#define TERMCHART_MATH_SPATIAL3D_VORONOI3D_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/delaunay3d.hpp"

namespace termchart::math::spatial3d {

// 一个 site 的 Voronoi 骨架构件：相邻四面体下标 + 它们的外心。
struct VoronoiCell {
    std::uint32_t site = 0;
    std::vector<std::uint32_t> tet_indices;
    std::vector<Vec3> vertices;  // 外心序列（与 tet_indices 同序）

    [[nodiscard]] Vec3 centroid() const noexcept {
        Vec3 s{0.0, 0.0, 0.0};
        for (const auto& p : vertices) s = s + p;
        return vertices.empty() ? s : s * (1.0 / static_cast<double>(vertices.size()));
    }
};

struct Voronoi3D {
    std::vector<Vec3> sites;
    std::vector<VoronoiCell> cells;  // 下标 = site 下标，空单元的 vertices 也是空
};

[[nodiscard]] inline Voronoi3D voronoi_from_delaunay(const Delaunay3D& delaunay) {
    Voronoi3D out;
    out.sites = delaunay.points;
    out.cells.resize(delaunay.points.size());
    for (std::uint32_t s = 0; s < out.cells.size(); ++s) out.cells[s].site = s;

    for (std::uint32_t t = 0; t < delaunay.tets.size(); ++t) {
        const Vec3& cc = delaunay.circumcenters[t];
        for (std::uint32_t v : delaunay.tets[t]) {
            if (v >= out.cells.size()) continue;  // 超四面体残留（正常应在 delaunay 里被过滤）
            out.cells[v].tet_indices.push_back(t);
            out.cells[v].vertices.push_back(cc);
        }
    }
    return out;
}

// 两个 site 是否 Delaunay 相邻（即 Voronoi 单元共享一个面）。这比"共享四面体"
// 弱一点：同一单元内的任意两点都会被判相邻，用于画邻接连线时这正是想要的。
[[nodiscard]] inline std::vector<std::array<std::uint32_t, 2>> voronoi_edges(const Delaunay3D& delaunay) {
    std::vector<std::array<std::uint32_t, 2>> edges;
    // 一条 Delaunay 边 = 四面体的 6 条棱；去重靠"排序后的有序对"线性查重，
    // 点数在几百量级时比哈希表更省事。
    for (const auto& t : delaunay.tets) {
        const int pairs[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};
        for (const auto& pr : pairs) {
            std::uint32_t a = t[static_cast<std::size_t>(pr[0])];
            std::uint32_t b = t[static_cast<std::size_t>(pr[1])];
            if (a > b) { const std::uint32_t tmp = a; a = b; b = tmp; }
            bool dup = false;
            for (const auto& e : edges) {
                if (e[0] == a && e[1] == b) {
                    dup = true;
                    break;
                }
            }
            if (!dup) edges.push_back({a, b});
        }
    }
    return edges;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_VORONOI3D_HPP
