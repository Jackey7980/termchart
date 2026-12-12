// surface_nets.hpp —— 快速等值面：每格一个顶点、每边一个四边形（header-only）
//
// Surface Nets 与 Marching Cubes 的区别只有两点：
//   1. **顶点在格内，不在格边上**——每格（含符号变化的格子）放一个顶点，位置取该格
//      所有穿越边交点（线性插值）的平均值。相邻格子天然共享顶点，不必去重。
//   2. **不需要 256 项查表**：格子的 8 个角点混合符号时，对 12 条边逐条判断是否穿越，
//      每条穿越边连接它周围 4 个格子的顶点，形成一个四边形。
// 代价是没有 MC 的形状保真（顶点被压到格心附近），收益是内存占用与实现量都显著更低，
// 且在纯终端可视化里（等值面最终要栅格化成字符/半块）这种精度差异基本看不出。
#ifndef TERMCHART_MATH_SPATIAL3D_SURFACE_NETS_HPP
#define TERMCHART_MATH_SPATIAL3D_SURFACE_NETS_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/spatial3d/volume_grid.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 立方体角点与棱的共享表（surface_nets / dual_contouring 共用，宏守卫避免重复定义）。
#ifndef TERMCHART_MATH_SPATIAL3D_ISO_TABLES
#define TERMCHART_MATH_SPATIAL3D_ISO_TABLES
namespace iso {

// 角点 i：bit0 = x、bit1 = y、bit2 = z。
inline constexpr int kCorner[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0},
                                      {0, 0, 1}, {1, 0, 1}, {0, 1, 1}, {1, 1, 1}};

// 12 条棱（角点对）：先 4 条沿 x，再 4 条沿 y，最后 4 条沿 z。
inline constexpr int kEdge[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
                                     {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

}  // namespace iso
#endif  // TERMCHART_MATH_SPATIAL3D_ISO_TABLES

inline constexpr std::uint32_t kNoIsoVertex = 0xffffffffu;

}  // namespace detail

struct SurfaceNetsResult {
    Mesh3 mesh;
    std::size_t vertex_cells = 0;  // 生成了顶点的格数（≈ 表面积 / 格面积）
};

// 等值面：phi < iso 视为内部。返回的三角形绕序保证法线朝外（phi 增大方向）。
inline SurfaceNetsResult surface_nets(const VolumeGrid& grid, double iso = 0.0) {
    SurfaceNetsResult out;
    const int nx = static_cast<int>(grid.nx());
    const int ny = static_cast<int>(grid.ny());
    const int nz = static_cast<int>(grid.nz());
    if (nx < 2 || ny < 2 || nz < 2) return out;

    const int cx = nx - 1;  // 格子数
    const int cy = ny - 1;
    const int cz = nz - 1;
    const auto cell_index = [cx, cy](int x, int y, int z) noexcept -> std::size_t {
        return (static_cast<std::size_t>(z) * static_cast<std::size_t>(cy) +
                static_cast<std::size_t>(y)) *
                   static_cast<std::size_t>(cx) +
               static_cast<std::size_t>(x);
    };
    const std::size_t cell_count =
        static_cast<std::size_t>(cx) * static_cast<std::size_t>(cy) * static_cast<std::size_t>(cz);

    // 每格一个顶点槽位；未生成顶点的是 kNoIsoVertex。
    std::vector<std::uint32_t> cell_vertex(cell_count, detail::kNoIsoVertex);
    std::vector<std::size_t> node_index(8, 0);
    // 三线性插值：phi 从 a 走到 b，iso 的位置参数 t。
    const auto crossing = [&grid, iso](int ax, int ay, int az, int bx, int by, int bz,
                                       Vec3& pos) -> bool {
        const double va = grid.at(static_cast<std::size_t>(ax), static_cast<std::size_t>(ay),
                                  static_cast<std::size_t>(az));
        const double vb = grid.at(static_cast<std::size_t>(bx), static_cast<std::size_t>(by),
                                  static_cast<std::size_t>(bz));
        if ((va < iso) == (vb < iso)) return false;
        const double denom = vb - va;
        const double t = (std::fabs(denom) > 1e-300) ? (iso - va) / denom : 0.5;
        const Vec3 pa = grid.to_world(static_cast<double>(ax), static_cast<double>(ay), static_cast<double>(az));
        const Vec3 pb = grid.to_world(static_cast<double>(bx), static_cast<double>(by), static_cast<double>(bz));
        pos = pa + (pb - pa) * t;
        return true;
    };

    // ---- 1. 每格一个顶点：穿越边交点的平均 ----
    for (int z = 0; z < cz; ++z) {
        for (int y = 0; y < cy; ++y) {
            for (int x = 0; x < cx; ++x) {
                int sign_mask = 0;
                for (int c = 0; c < 8; ++c) {
                    const double v = grid.at(static_cast<std::size_t>(x + detail::iso::kCorner[c][0]),
                                             static_cast<std::size_t>(y + detail::iso::kCorner[c][1]),
                                             static_cast<std::size_t>(z + detail::iso::kCorner[c][2]));
                    if (v < iso) sign_mask |= (1 << c);
                }
                if (sign_mask == 0 || sign_mask == 0xff) continue;  // 全内或全外

                Vec3 sum{0.0, 0.0, 0.0};
                int hits = 0;
                for (const auto& e : detail::iso::kEdge) {
                    const int* a = detail::iso::kCorner[e[0]];
                    const int* b = detail::iso::kCorner[e[1]];
                    Vec3 pos{};
                    if (crossing(x + a[0], y + a[1], z + a[2], x + b[0], y + b[1], z + b[2], pos)) {
                        sum = sum + pos;
                        ++hits;
                    }
                }
                if (hits == 0) continue;
                const std::uint32_t id = static_cast<std::uint32_t>(out.mesh.positions.size());
                out.mesh.positions.push_back(sum * (1.0 / static_cast<double>(hits)));
                cell_vertex[cell_index(x, y, z)] = id;
                ++out.vertex_cells;
            }
        }
    }
    if (out.mesh.positions.empty()) return out;

    const auto vertex_of = [&](int x, int y, int z) {
        return x < 0 || y < 0 || z < 0 || x >= cx || y >= cy || z >= cz
                   ? detail::kNoIsoVertex
                   : cell_vertex[cell_index(x, y, z)];
    };

    // 发出四边形（4 个格子顶点）。winding 用几何法线对齐 axis_positive 判定，
    // 不靠手推符号：负一侧 → 正一侧的方向就是等值面外法线。
    const auto emit_quad = [&](std::uint32_t v0, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3,
                               const Vec3& axis_positive) {
        if (v0 == detail::kNoIsoVertex || v1 == detail::kNoIsoVertex || v2 == detail::kNoIsoVertex ||
            v3 == detail::kNoIsoVertex) {
            return;
        }
        const Vec3& p0 = out.mesh.positions[v0];
        const Vec3& p1 = out.mesh.positions[v1];
        const Vec3& p2 = out.mesh.positions[v2];
        const Vec3& p3 = out.mesh.positions[v3];
        const Vec3 n = cross(p2 - p0, p3 - p1);
        if (n.dot(axis_positive) >= 0.0) {
            out.mesh.add_triangle(v0, v1, v2);
            out.mesh.add_triangle(v0, v2, v3);
        } else {
            out.mesh.add_triangle(v0, v3, v2);
            out.mesh.add_triangle(v0, v2, v1);
        }
    };

    // ---- 2. 每条穿越的网格边 → 连接它周围 4 个格子的顶点 ----
    for (int z = 1; z < nz - 1; ++z) {
        for (int y = 1; y < ny - 1; ++y) {
            for (int x = 1; x < nx - 1; ++x) {
                const double v0 = grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y),
                                          static_cast<std::size_t>(z));
                const bool in0 = v0 < iso;
                // x 方向边：(x,y,z)-(x+1,y,z)，周围 4 格在 y/z 方向各占一侧。
                if (in0 != (grid.at(static_cast<std::size_t>(x + 1), static_cast<std::size_t>(y),
                                    static_cast<std::size_t>(z)) < iso)) {
                    emit_quad(vertex_of(x, y - 1, z - 1), vertex_of(x, y, z - 1), vertex_of(x, y, z),
                              vertex_of(x, y - 1, z), Vec3{1.0, 0.0, 0.0});
                }
                if (in0 != (grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y + 1),
                                    static_cast<std::size_t>(z)) < iso)) {
                    emit_quad(vertex_of(x - 1, y, z - 1), vertex_of(x - 1, y, z), vertex_of(x, y, z),
                              vertex_of(x, y, z - 1), Vec3{0.0, 1.0, 0.0});
                }
                if (in0 != (grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y),
                                    static_cast<std::size_t>(z + 1)) < iso)) {
                    emit_quad(vertex_of(x - 1, y - 1, z), vertex_of(x, y - 1, z), vertex_of(x, y, z),
                              vertex_of(x - 1, y, z), Vec3{0.0, 0.0, 1.0});
                }
            }
        }
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SURFACE_NETS_HPP
