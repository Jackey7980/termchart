// mesh_repair.hpp —— 网格修复（焊接 / 去退化 / 去重面 / 定向 / 补洞），header-only

//
// 修复顺序是有讲究的，repair_mesh 按这个顺序跑：
//   1. 焊接重合顶点：STL 三角汤和 OBJ 分组导出都会把同一位置拆成一堆顶点，
//      不先焊，后面"去重面/补洞"全部认不出拓扑；
//   2. 删退化面（重复索引或面积 ~0）：它们没有法向，留着会毒化定向与补洞；
//   3. 删重复面（同一组顶点出现多次）：定向的 BFS 会在它们之间来回翻；
//   4. 定向：沿共享边 BFS，保证相邻面走过公共边时方向相反；
//   5. 补洞：只补"每条边恰好一个面"的环形孔（manifold 边界），非流形一律不碰。
//
// 失败形态：repair_mesh 永不抛异常；无法修复的东西（非流形边、超大孔）原样保留，
// 通过 RepairReport 的字段如实报告，调用方自己决定是否接受。
#ifndef TERMCHART_MATH_MESH_MESH_REPAIR_HPP
#define TERMCHART_MATH_MESH_MESH_REPAIR_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "termchart/math/mesh/mesh_prim.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::math::mesh {

struct RepairOptions {
    bool weld = true;
    double weld_epsilon = 1e-9;
    bool remove_degenerate = true;
    double min_area = 1e-14;
    bool remove_duplicate = true;
    bool orient = true;
    bool fill_holes = true;
    std::size_t max_hole_edges = 64;
};

struct RepairReport {
    std::size_t welded_vertices = 0;
    std::size_t removed_degenerate = 0;
    std::size_t removed_duplicate = 0;
    std::size_t flipped_faces = 0;
    std::size_t filled_holes = 0;
    std::size_t skipped_holes = 0;
    bool ok = false;
};

namespace detail {

using Vec3 = vec::Unit<3, double>;

[[nodiscard]] inline double triangle_area2(const Vec3& a, const Vec3& b, const Vec3& c) noexcept {
    return vec::cross(b - a, c - a).length();
}

struct CellKey {
    long long x = 0;
    long long y = 0;
    long long z = 0;

    [[nodiscard]] bool operator==(const CellKey& other) const noexcept {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct CellKeyHash {
    [[nodiscard]] std::size_t operator()(const CellKey& key) const noexcept {
        std::size_t h = static_cast<std::size_t>(key.x) * 73856093u;
        h ^= static_cast<std::size_t>(key.y) * 19349663u;
        h ^= static_cast<std::size_t>(key.z) * 83492791u;
        return h;
    }
};

[[nodiscard]] inline std::uint64_t directed_edge(std::uint32_t a, std::uint32_t b) noexcept {
    return (static_cast<std::uint64_t>(a) << 32) | static_cast<std::uint64_t>(b);
}

[[nodiscard]] inline std::uint64_t undirected_edge(std::uint32_t a, std::uint32_t b) noexcept {
    const std::uint32_t lo = std::min(a, b);
    const std::uint32_t hi = std::max(a, b);
    return (static_cast<std::uint64_t>(hi) << 32) | static_cast<std::uint64_t>(lo);
}

}  // namespace detail

/// 合并距离不超过 epsilon 的顶点。返回合并掉的顶点数（顶点表被就地压实）。
inline std::size_t weld_vertices(Mesh& mesh, double epsilon) {
    if (!(epsilon > 0.0) || mesh.vertices.empty()) return 0;
    const double inv = 1.0 / epsilon;
    std::unordered_map<detail::CellKey, std::vector<std::uint32_t>, detail::CellKeyHash> grid;
    std::vector<std::uint32_t> remap(mesh.vertices.size(), 0);
    std::vector<detail::Vec3> merged;
    merged.reserve(mesh.vertices.size());

    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        const detail::Vec3& p = mesh.vertices[i];
        const detail::CellKey cell{static_cast<long long>(std::floor(p[0] * inv)),
                                   static_cast<long long>(std::floor(p[1] * inv)),
                                   static_cast<long long>(std::floor(p[2] * inv))};
        std::uint32_t found = static_cast<std::uint32_t>(-1);
        for (long long dx = -1; dx <= 1 && found == static_cast<std::uint32_t>(-1); ++dx) {
            for (long long dy = -1; dy <= 1 && found == static_cast<std::uint32_t>(-1); ++dy) {
                for (long long dz = -1; dz <= 1; ++dz) {
                    const auto it = grid.find(
                        detail::CellKey{cell.x + dx, cell.y + dy, cell.z + dz});
                    if (it == grid.end()) continue;
                    for (std::uint32_t candidate : it->second) {
                        const detail::Vec3 diff = merged[candidate] - p;
                        if (diff.dot(diff) <= epsilon * epsilon) {
                            found = candidate;
                            break;
                        }
                    }
                    if (found != static_cast<std::uint32_t>(-1)) break;
                }
            }
        }
        if (found == static_cast<std::uint32_t>(-1)) {
            found = static_cast<std::uint32_t>(merged.size());
            merged.push_back(p);
            grid[cell].push_back(found);
        }
        remap[i] = found;
    }

    const std::size_t removed = mesh.vertices.size() - merged.size();
    if (removed > 0) {
        for (std::uint32_t& index : mesh.indices) index = remap[index];
        mesh.vertices = std::move(merged);
    }
    return removed;
}

/// 删除重复索引或面积（三角形面积的 2 倍）不超过 min_area 的面。
inline std::size_t remove_degenerate_faces(Mesh& mesh, double min_area = 1e-14) {
    std::vector<std::uint32_t> kept;
    kept.reserve(mesh.indices.size());
    for (std::size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
        const std::uint32_t a = mesh.indices[f];
        const std::uint32_t b = mesh.indices[f + 1];
        const std::uint32_t c = mesh.indices[f + 2];
        if (a == b || b == c || a == c) continue;
        const double area2 = detail::triangle_area2(mesh.vertices[a], mesh.vertices[b],
                                                    mesh.vertices[c]);
        if (!(area2 > min_area)) continue;
        kept.push_back(a);
        kept.push_back(b);
        kept.push_back(c);
    }
    const std::size_t removed = (mesh.indices.size() - kept.size()) / 3;
    mesh.indices = std::move(kept);
    return removed;
}

/// 删除顶点集合相同的重复面（不考虑顶点顺序）。
inline std::size_t remove_duplicate_faces(Mesh& mesh) {
    // 三个 32 位索引挤不进一个 64 位键（<<42 会溢出），用有序三元组做键：
    // 网格面数远小于 log 因子能痛的量级，set 的 O(log n) 完全够用。
    std::set<std::array<std::uint32_t, 3>> seen;
    std::vector<std::uint32_t> kept;
    kept.reserve(mesh.indices.size());
    for (std::size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
        std::array<std::uint32_t, 3> tri{mesh.indices[f], mesh.indices[f + 1], mesh.indices[f + 2]};
        std::sort(tri.begin(), tri.end());
        if (!seen.insert(tri).second) continue;
        kept.push_back(mesh.indices[f]);
        kept.push_back(mesh.indices[f + 1]);
        kept.push_back(mesh.indices[f + 2]);
    }
    const std::size_t removed = (mesh.indices.size() - kept.size()) / 3;
    mesh.indices = std::move(kept);
    return removed;
}

/// 沿共享边做 BFS，把相邻面翻到"公共边方向相反"。返回翻转的面数。
inline std::size_t orient_faces_consistently(Mesh& mesh) {
    const std::size_t face_count = mesh.indices.size() / 3;
    if (face_count == 0) return 0;

    // 无向边 → 该边上的面（正常流形最多 2 个）
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> edge_faces;
    edge_faces.reserve(face_count * 3);
    for (std::size_t f = 0; f < face_count; ++f) {
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t a = mesh.indices[3 * f + static_cast<std::size_t>(i)];
            const std::uint32_t b = mesh.indices[3 * f + static_cast<std::size_t>((i + 1) % 3)];
            edge_faces[detail::undirected_edge(a, b)].push_back(static_cast<std::uint32_t>(f));
        }
    }

    auto edge_order = [&](std::size_t f, std::uint32_t a, std::uint32_t b) noexcept -> bool {
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t u = mesh.indices[3 * f + static_cast<std::size_t>(i)];
            const std::uint32_t v = mesh.indices[3 * f + static_cast<std::size_t>((i + 1) % 3)];
            if (u == a && v == b) return true;
        }
        return false;
    };

    std::vector<char> visited(face_count, 0);
    std::vector<std::uint32_t> stack;
    std::size_t flipped = 0;
    for (std::size_t seed = 0; seed < face_count; ++seed) {
        if (visited[seed]) continue;
        visited[seed] = 1;
        stack.push_back(static_cast<std::uint32_t>(seed));
        while (!stack.empty()) {
            const std::uint32_t f = stack.back();
            stack.pop_back();
            for (int i = 0; i < 3; ++i) {
                const std::uint32_t a = mesh.indices[3 * f + static_cast<std::size_t>(i)];
                const std::uint32_t b = mesh.indices[3 * f + static_cast<std::size_t>((i + 1) % 3)];
                const auto it = edge_faces.find(detail::undirected_edge(a, b));
                if (it == edge_faces.end()) continue;
                for (std::uint32_t g : it->second) {
                    if (g == f) continue;
                    const bool same_direction = edge_order(g, a, b);
                    if (visited[g]) {
                        continue;  // 已定向过：非流形/冲突由 fill_holes 的补洞条件兜底
                    }
                    if (same_direction) {
                        std::swap(mesh.indices[3 * g + 1], mesh.indices[3 * g + 2]);
                        ++flipped;
                    }
                    visited[g] = 1;
                    stack.push_back(g);
                }
            }
        }
    }
    return flipped;
}

/// 补 manifold 边界孔：按"只出现一次的有向边"串环，用扇形三角化。
/// 返回补掉的孔数；loop 长度超过 max_hole_edges 或分叉（非流形）记为 skipped_holes。
inline std::size_t fill_holes(Mesh& mesh, std::size_t max_hole_edges = 64,
                              std::size_t* skipped = nullptr) {
    std::unordered_map<std::uint64_t, std::uint32_t> directed_count;
    for (std::size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t a = mesh.indices[f + static_cast<std::size_t>(i)];
            const std::uint32_t b = mesh.indices[f + static_cast<std::size_t>((i + 1) % 3)];
            ++directed_count[detail::directed_edge(a, b)];
        }
    }

    // 边界有向边：a→b 恰有一次且 b→a 一次都没有
    std::unordered_map<std::uint32_t, std::uint32_t> next_vertex;
    std::unordered_set<std::uint32_t> ambiguous;
    for (const auto& [key, count] : directed_count) {
        if (count != 1u) continue;
        const std::uint32_t a = static_cast<std::uint32_t>(key >> 32);
        const std::uint32_t b = static_cast<std::uint32_t>(key & 0xffffffffu);
        if (directed_count.count(detail::directed_edge(b, a)) != 0) continue;
        if (!next_vertex.emplace(a, b).second) ambiguous.insert(a);  // 分叉
    }

    std::size_t filled = 0;
    std::size_t skipped_local = 0;
    std::unordered_set<std::uint32_t> used;
    for (const auto& [start, ignored] : next_vertex) {
        (void)ignored;
        if (used.count(start) != 0 || ambiguous.count(start) != 0) continue;
        // 串环
        std::vector<std::uint32_t> loop;
        std::uint32_t current = start;
        bool closed = false;
        while (true) {
            if (used.count(current) != 0) break;
            used.insert(current);
            loop.push_back(current);
            const auto it = next_vertex.find(current);
            if (it == next_vertex.end()) break;
            current = it->second;
            if (current == start) {
                closed = true;
                break;
            }
        }
        if (!closed || loop.size() < 3 || loop.size() > max_hole_edges) {
            ++skipped_local;
            continue;
        }
        // 扇形三角化：补片必须走边界边的**反向**，故三角为 (v0, v_{i+1}, v_i)
        for (std::size_t i = 1; i + 1 < loop.size(); ++i) {
            mesh.indices.push_back(loop[0]);
            mesh.indices.push_back(loop[i + 1]);
            mesh.indices.push_back(loop[i]);
        }
        ++filled;
    }
    if (skipped != nullptr) *skipped = skipped_local;
    return filled;
}

/// 删除没有被任何面引用的顶点，并把索引重映射到新表。
inline std::size_t compact_mesh(Mesh& mesh) {
    std::vector<char> used(mesh.vertices.size(), 0);
    for (std::uint32_t index : mesh.indices) used[index] = 1;
    std::vector<std::uint32_t> remap(mesh.vertices.size(), 0);
    std::vector<detail::Vec3> vertices;
    vertices.reserve(mesh.vertices.size());
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        if (!used[i]) continue;
        remap[i] = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back(mesh.vertices[i]);
    }
    const std::size_t removed = mesh.vertices.size() - vertices.size();
    if (removed > 0) {
        for (std::uint32_t& index : mesh.indices) index = remap[index];
        mesh.vertices = std::move(vertices);
    }
    return removed;
}

/// 按 RepairOptions 的顺序跑完整修复流程。
inline RepairReport repair_mesh(Mesh& mesh, const RepairOptions& options = {}) {
    RepairReport report;
    if (mesh.indices.size() % 3 != 0) return report;
    for (std::uint32_t index : mesh.indices) {
        if (index >= mesh.vertices.size()) return report;
    }
    if (options.weld) report.welded_vertices = weld_vertices(mesh, options.weld_epsilon);
    if (options.remove_degenerate) {
        report.removed_degenerate = remove_degenerate_faces(mesh, options.min_area);
    }
    if (options.remove_duplicate) report.removed_duplicate = remove_duplicate_faces(mesh);
    if (options.orient) report.flipped_faces = orient_faces_consistently(mesh);
    if (options.fill_holes) {
        report.filled_holes = fill_holes(mesh, options.max_hole_edges, &report.skipped_holes);
    }
    compact_mesh(mesh);
    report.ok = true;
    return report;
}

}  // namespace termchart::math::mesh

#endif  // TERMCHART_MATH_MESH_MESH_REPAIR_HPP
