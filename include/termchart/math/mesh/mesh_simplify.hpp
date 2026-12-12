// mesh_simplify.hpp —— 二次误差度量（QEM）边折叠简化，header-only

//
// 算法：Garland–Heckbert 的二次误差。每个顶点累积其相邻面的平面二次型
// Q_v = Σ_f w_f · (n_f, d_f)(n_f, d_f)ᵀ（w_f 取三角形面积），折叠边 (a, b) 的代价
// 是 min_p (pᵀ(Q_a + Q_b)p)；最优 p 由 3×3 线性方程解出，**矩阵奇异时**（平面、
// 共线等退化配置）不硬求广义逆，退化为在两端点与中点里取代价最小者——这比
// "加个 1e-8 正则强行求逆"稳，也不会把顶点甩到远处。
//
// 贪心顺序靠惰性堆：每个顶点带版本号，折叠后旧候选的版本失配即跳过。
// 只折叠"共享一条边"的顶点对；折叠非法（会翻转面）时放弃该候选。
//
// 失败形态：
//   - 输入不是三角网格（indices 非 3 的倍数）或顶点索引越界：返回空网格；
//   - target_triangles >= 现有面数：原样返回（不增面）；
//   - 无法再折叠（全部候选非法/堆空）：返回当前网格，reached_target=false。
#ifndef TERMCHART_MATH_MESH_MESH_SIMPLIFY_HPP
#define TERMCHART_MATH_MESH_MESH_SIMPLIFY_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <unordered_set>
#include <utility>
#include <vector>

#include "termchart/math/mesh/mesh_prim.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::math::mesh {

struct SimplifyResult {
    Mesh mesh;
    std::size_t triangles = 0;
    std::size_t collapsed = 0;
    bool reached_target = false;
    bool ok = false;
};

namespace detail {

using Vec3 = vec::Unit<3, double>;

/// 对称 4×4 二次型（只存上三角 10 项，行主序 a00 a01 a02 a03 a11 a12 a13 a22 a23 a33）
struct Quadric {
    std::array<double, 10> q{};

    void add_plane(const Vec3& normal, double offset, double weight) noexcept {
        const double a = normal[0], b = normal[1], c = normal[2], d = offset;
        q[0] += weight * a * a;
        q[1] += weight * a * b;
        q[2] += weight * a * c;
        q[3] += weight * a * d;
        q[4] += weight * b * b;
        q[5] += weight * b * c;
        q[6] += weight * b * d;
        q[7] += weight * c * c;
        q[8] += weight * c * d;
        q[9] += weight * d * d;
    }

    void add(const Quadric& other) noexcept {
        for (std::size_t i = 0; i < q.size(); ++i) q[i] += other.q[i];
    }

    [[nodiscard]] double error(const Vec3& p) const noexcept {
        const double x = p[0], y = p[1], z = p[2];
        return q[0] * x * x + 2.0 * q[1] * x * y + 2.0 * q[2] * x * z + 2.0 * q[3] * x +
               q[4] * y * y + 2.0 * q[5] * y * z + 2.0 * q[6] * y + q[7] * z * z +
               2.0 * q[8] * z + q[9];
    }
};

/// 解 (Q_a + Q_b) 的极小点。行主序 3×3：[[q0,q1,q2],[q1,q4,q5],[q2,q5,q7]]，右端 −[q3,q6,q8]。
[[nodiscard]] inline bool optimal_position(const Quadric& q, Vec3& out) noexcept {
    const double a00 = q.q[0], a01 = q.q[1], a02 = q.q[2];
    const double a11 = q.q[4], a12 = q.q[5], a22 = q.q[7];
    const double det = a00 * (a11 * a22 - a12 * a12) - a01 * (a01 * a22 - a12 * a02) +
                       a02 * (a01 * a12 - a11 * a02);
    if (!(std::abs(det) > 1e-14)) return false;
    const double b0 = -q.q[3], b1 = -q.q[6], b2 = -q.q[8];
    const double inv = 1.0 / det;
    // 伴随矩阵解
    const double x = inv * ((a11 * a22 - a12 * a12) * b0 + (a02 * a12 - a01 * a22) * b1 +
                            (a01 * a12 - a02 * a11) * b2);
    const double y = inv * ((a02 * a12 - a01 * a22) * b0 + (a00 * a22 - a02 * a02) * b1 +
                            (a01 * a02 - a00 * a12) * b2);
    const double z = inv * ((a01 * a12 - a02 * a11) * b0 + (a01 * a02 - a00 * a12) * b1 +
                            (a00 * a11 - a01 * a01) * b2);
    out = Vec3{x, y, z};
    return true;
}

struct EdgeCandidate {
    double cost;
    std::uint32_t a;
    std::uint32_t b;
    std::uint32_t version_a;
    std::uint32_t version_b;

    [[nodiscard]] bool operator<(const EdgeCandidate& other) const noexcept {
        return cost > other.cost;  // priority_queue 是大顶堆，代价小的先出
    }
};

struct Triangle {
    std::array<std::uint32_t, 3> v{};
    bool alive = true;
};

}  // namespace detail

/// 简化到目标面数（target_triangles）。max_flip_cos 用于拒掉会翻转朝向的折叠：
/// 折叠前后相邻面法向的夹角余弦不得低于该值（默认 0，即不许翻过 90°）。
[[nodiscard]] inline SimplifyResult simplify_qem(const Mesh& input, std::size_t target_triangles,
                                                 double max_flip_cos = 0.0) {
    SimplifyResult result;
    const std::size_t n = input.vertices.size();
    if (n == 0 || input.indices.size() % 3 != 0) return result;
    for (std::uint32_t index : input.indices) {
        if (index >= n) return result;
    }

    const std::size_t face_count = input.indices.size() / 3;
    if (target_triangles >= face_count) {
        result.mesh = input;
        result.triangles = face_count;
        result.reached_target = true;
        result.ok = true;
        return result;
    }

    std::vector<detail::Triangle> faces(face_count);
    for (std::size_t f = 0; f < face_count; ++f) {
        faces[f].v = {input.indices[3 * f], input.indices[3 * f + 1], input.indices[3 * f + 2]};
    }

    std::vector<std::vector<std::uint32_t>> vertex_faces(n);
    for (std::size_t f = 0; f < face_count; ++f) {
        for (std::uint32_t v : faces[f].v) vertex_faces[v].push_back(static_cast<std::uint32_t>(f));
    }

    std::vector<detail::Quadric> quadrics(n);
    for (const detail::Triangle& face : faces) {
        const detail::Vec3& p0 = input.vertices[face.v[0]];
        const detail::Vec3& p1 = input.vertices[face.v[1]];
        const detail::Vec3& p2 = input.vertices[face.v[2]];
        const detail::Vec3 normal = vec::cross(p1 - p0, p2 - p0);
        const double area2 = normal.length();
        if (!(area2 > 0.0)) continue;
        const detail::Vec3 unit = normal / area2;
        const double offset = -unit.dot(p0);
        for (std::uint32_t v : face.v) quadrics[v].add_plane(unit, offset, 0.5 * area2);
    }

    std::vector<detail::Vec3> positions = input.vertices;
    std::vector<std::uint32_t> version(n, 0);
    std::vector<bool> alive_vertex(n, true);
    std::unordered_set<std::uint64_t> seen_edges;

    auto edge_key = [](std::uint32_t a, std::uint32_t b) noexcept -> std::uint64_t {
        const std::uint64_t lo = std::min(a, b);
        const std::uint64_t hi = std::max(a, b);
        return (hi << 32) | lo;
    };

    auto make_candidate = [&](std::uint32_t a, std::uint32_t b) -> detail::EdgeCandidate {
        detail::Quadric sum = quadrics[a];
        sum.add(quadrics[b]);
        detail::EdgeCandidate candidate{};
        candidate.a = a;
        candidate.b = b;
        candidate.version_a = version[a];
        candidate.version_b = version[b];
        detail::Vec3 best{};
        if (detail::optimal_position(sum, best)) {
            candidate.cost = sum.error(best);
        } else {
            // 退化配置：端点 / 中点三选一，不再硬求逆
            candidate.cost = std::numeric_limits<double>::infinity();
            const detail::Vec3 middle = (positions[a] + positions[b]) * 0.5;
            for (const detail::Vec3& probe : {positions[a], positions[b], middle}) {
                const double cost = sum.error(probe);
                if (cost < candidate.cost) candidate.cost = cost;
            }
        }
        if (!(candidate.cost >= 0.0)) candidate.cost = 0.0;  // 数值噪声可能给负值
        return candidate;
    };

    std::priority_queue<detail::EdgeCandidate> queue;
    for (const detail::Triangle& face : faces) {
        for (std::size_t i = 0; i < 3; ++i) {
            const std::uint32_t a = face.v[i];
            const std::uint32_t b = face.v[(i + 1) % 3];
            if (a == b) continue;
            if (!seen_edges.insert(edge_key(a, b)).second) continue;
            queue.push(make_candidate(a, b));
        }
    }

    // 折叠 (a, b) 是否会让某个相邻面翻转：比较该面折叠前后的法向。
    auto collapse_would_flip = [&](std::uint32_t keep, std::uint32_t drop,
                                   const detail::Vec3& target) noexcept -> bool {
        for (std::uint32_t f : vertex_faces[keep]) {
            if (!faces[f].alive) continue;
            // 折叠后 a、b 都映射到 target：两者都出现在该面里时就退化了，直接跳过
            bool degenerate = false;
            std::array<detail::Vec3, 3> after{};
            for (std::size_t i = 0; i < 3; ++i) {
                const std::uint32_t v = faces[f].v[i];
                if (v == drop) {
                    degenerate = true;
                    break;
                }
                after[i] = (v == keep) ? target : positions[v];
            }
            if (degenerate) continue;
            // 注意用 positions（已折叠过的当前位置），不能回读原始顶点表
            const detail::Vec3& p0 = positions[faces[f].v[0]];
            const detail::Vec3& p1 = positions[faces[f].v[1]];
            const detail::Vec3& p2 = positions[faces[f].v[2]];
            const detail::Vec3 before = vec::cross(p1 - p0, p2 - p0);
            const detail::Vec3 now = vec::cross(after[1] - after[0], after[2] - after[0]);
            if (before.length() == 0.0 || now.length() == 0.0) continue;
            if (before.dot(now) / (before.length() * now.length()) < max_flip_cos) return true;
        }
        return false;
    };

    std::size_t alive_faces = face_count;
    std::size_t collapsed = 0;
    while (alive_faces > target_triangles && !queue.empty()) {
        const detail::EdgeCandidate candidate = queue.top();
        queue.pop();
        if (candidate.a >= n || candidate.b >= n) continue;
        if (!alive_vertex[candidate.a] || !alive_vertex[candidate.b]) continue;
        if (version[candidate.a] != candidate.version_a ||
            version[candidate.b] != candidate.version_b) {
            continue;  // 过期候选
        }
        const std::uint32_t keep = candidate.a;
        const std::uint32_t drop = candidate.b;

        detail::Quadric sum = quadrics[keep];
        sum.add(quadrics[drop]);
        detail::Vec3 target{};
        if (!detail::optimal_position(sum, target)) {
            target = (positions[keep] + positions[drop]) * 0.5;
        }
        if (collapse_would_flip(keep, drop, target)) continue;

        // 正式折叠：drop 的所有面改接 keep，退化面删除
        positions[keep] = target;
        quadrics[keep] = sum;
        for (std::uint32_t f : vertex_faces[drop]) {
            if (!faces[f].alive) continue;
            bool had_keep = false;
            for (std::uint32_t v : faces[f].v) {
                if (v == keep) had_keep = true;
            }
            for (std::uint32_t& v : faces[f].v) {
                if (v == drop) v = keep;
            }
            if (faces[f].v[0] == faces[f].v[1] || faces[f].v[1] == faces[f].v[2] ||
                faces[f].v[0] == faces[f].v[2]) {
                faces[f].alive = false;
                --alive_faces;
                for (std::uint32_t v : faces[f].v) {
                    auto& list = vertex_faces[v];
                    list.erase(std::remove(list.begin(), list.end(), f), list.end());
                }
                continue;
            }
            if (!had_keep) vertex_faces[keep].push_back(f);
        }
        vertex_faces[drop].clear();
        alive_vertex[drop] = false;
        ++version[keep];
        ++version[drop];
        ++collapsed;

        // keep 的新邻域边全部重新入堆
        std::unordered_set<std::uint64_t> local;
        for (std::uint32_t f : vertex_faces[keep]) {
            if (!faces[f].alive) continue;
            for (std::size_t i = 0; i < 3; ++i) {
                const std::uint32_t a = faces[f].v[i];
                const std::uint32_t b = faces[f].v[(i + 1) % 3];
                if (a == b || a == drop || b == drop) continue;
                if (!alive_vertex[a] || !alive_vertex[b]) continue;
                if (!local.insert(edge_key(a, b)).second) continue;
                queue.push(make_candidate(a, b));
            }
        }
    }

    // 压实：只保留活顶点与活面
    std::vector<std::uint32_t> remap(n, std::numeric_limits<std::uint32_t>::max());
    std::vector<detail::Vec3> out_vertices;
    out_vertices.reserve(n);
    for (std::size_t v = 0; v < n; ++v) {
        if (!alive_vertex[v]) continue;
        remap[v] = static_cast<std::uint32_t>(out_vertices.size());
        out_vertices.push_back(positions[v]);
    }
    std::vector<std::uint32_t> out_indices;
    out_indices.reserve(alive_faces * 3);
    for (const detail::Triangle& face : faces) {
        if (!face.alive) continue;
        out_indices.push_back(remap[face.v[0]]);
        out_indices.push_back(remap[face.v[1]]);
        out_indices.push_back(remap[face.v[2]]);
    }

    result.mesh.vertices = std::move(out_vertices);
    result.mesh.indices = std::move(out_indices);
    result.triangles = result.mesh.indices.size() / 3;
    result.collapsed = collapsed;
    result.reached_target = result.triangles <= target_triangles;
    result.ok = true;
    return result;
}

}  // namespace termchart::math::mesh

#endif  // TERMCHART_MATH_MESH_MESH_SIMPLIFY_HPP
