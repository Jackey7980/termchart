// remesh.hpp —— 各向同性重网格（目标边长 + 切向松弛，header-only）
//
// 每轮迭代四步（Botsch & Kobbelt 的 incremental isotropic remeshing）：
//   split（边长 > split_ratio·L 插中点）→ collapse（< collapse_ratio·L 坍缩）
//   → flip（按 valence 偏离 6 的能量下降翻内边）→ relax（切向 Laplacian + 投影回原曲面）。
//
// 为什么松弛后必须投影回输入曲面：纯切向松弛会沿曲面滑动，几轮后薄壳会明显缩水；
// 用"原始网格最近点"作投影目标，重网格顶点始终贴在输入曲面上。
// 边界默认钉死（boundary_fixed）：破坏边界折线比留几条过短的边更糟。
#ifndef TERMCHART_MATH_SPATIAL3D_REMESH_HPP
#define TERMCHART_MATH_SPATIAL3D_REMESH_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <unordered_map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct RemeshOptions {
    int iterations = 3;
    int relax_steps = 3;
    double split_ratio = 4.0 / 3.0;
    double collapse_ratio = 4.0 / 5.0;
    double relax_lambda = 0.5;
    bool project = true;
    bool boundary_fixed = true;
};

struct RemeshResult {
    Mesh3 mesh;
    double target_edge_length = 0.0;
    std::size_t splits = 0;
    std::size_t collapses = 0;
    std::size_t flips = 0;

    [[nodiscard]] double mean_edge_length() const {
        double sum = 0.0;
        std::size_t count = 0;
        for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            for (std::size_t k = 0; k < 3; ++k) {
                const Vec3& a = mesh.positions[mesh.indices[i + k]];
                const Vec3& b = mesh.positions[mesh.indices[i + (k + 1) % 3]];
                sum += (b - a).length();
                ++count;
            }
        }
        return count == 0 ? 0.0 : sum / static_cast<double>(count);
    }
};

namespace detail {

using RemeshFace = std::array<std::uint32_t, 3>;

// 三角形上离 p 最近的点（Ericson 的七区域判定）。
inline Vec3 closest_point_on_triangle(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const double d1 = ab.dot(ap), d2 = ac.dot(ap);
    if (d1 <= 0.0 && d2 <= 0.0) return a;
    const Vec3 bp = p - b;
    const double d3 = ab.dot(bp), d4 = ac.dot(bp);
    if (d3 >= 0.0 && d4 <= d3) return b;
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) return (d1 - d3) != 0.0 ? a + ab * (d1 / (d1 - d3)) : a;
    const Vec3 cp = p - c;
    const double d5 = ab.dot(cp), d6 = ac.dot(cp);
    if (d6 >= 0.0 && d5 <= d6) return c;
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) return (d2 - d6) != 0.0 ? a + ac * (d2 / (d2 - d6)) : a;
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        const double den = (d4 - d3) + (d5 - d6);
        return den != 0.0 ? b + (c - b) * ((d4 - d3) / den) : b;
    }
    const double den = va + vb + vc;
    if (!(std::fabs(den) > 0.0)) return a;
    return a + ab * (vb / den) + ac * (vc / den);
}

// 输入曲面上的最近点查询：均匀网格 + 按壳层外扩，找到解后用距离下界提前收敛。
class SurfaceProjector {
public:
    void build(const std::vector<Vec3>& pos, const std::vector<RemeshFace>& faces) {
        pos_ = &pos;
        tris_.clear();
        Vec3 lo{1e300, 1e300, 1e300}, hi{-1e300, -1e300, -1e300};
        for (const RemeshFace& f : faces) {
            const Vec3 n = cross(pos[f[1]] - pos[f[0]], pos[f[2]] - pos[f[0]]);
            if (!(n.length() > 0.0)) continue;
            tris_.push_back(f);
            for (std::uint32_t k = 0; k < 3; ++k) {
                const Vec3& v = pos[f[k]];
                lo = {std::fmin(lo.x, v.x), std::fmin(lo.y, v.y), std::fmin(lo.z, v.z)};
                hi = {std::fmax(hi.x, v.x), std::fmax(hi.y, v.y), std::fmax(hi.z, v.z)};
            }
        }
        if (tris_.empty()) {
            dim_ = {1, 1, 1};
            cell_ = 1.0;
            cells_.assign(1, {});
            return;
        }
        const Vec3 ext = hi - lo;
        const double m = std::fmax(ext.x, std::fmax(ext.y, ext.z));
        cell_ = m > 0.0 ? m / 24.0 : 1.0;
        origin_ = lo;
        for (std::size_t k = 0; k < 3; ++k) {
            dim_[k] = std::max(1, static_cast<int>(ext[k] / cell_) + 1);
        }
        cells_.assign(static_cast<std::size_t>(dim_[0]) * static_cast<std::size_t>(dim_[1]) *
                          static_cast<std::size_t>(dim_[2]),
                      {});
        for (std::uint32_t id = 0; id < tris_.size(); ++id) {
            auto a = cell_of(pos[tris_[id][0]]);
            auto b = cell_of(pos[tris_[id][1]]);
            auto c = cell_of(pos[tris_[id][2]]);
            for (int x = std::min({a[0], b[0], c[0]}); x <= std::max({a[0], b[0], c[0]}); ++x) {
                for (int y = std::min({a[1], b[1], c[1]}); y <= std::max({a[1], b[1], c[1]}); ++y) {
                    for (int z = std::min({a[2], b[2], c[2]}); z <= std::max({a[2], b[2], c[2]}); ++z) {
                        cells_[index(x, y, z)].push_back(id);
                    }
                }
            }
        }
    }

    [[nodiscard]] Vec3 project(const Vec3& p) const {
        if (tris_.empty()) return p;
        const std::array<int, 3> c = cell_of(p);
        double best2 = 1e300;
        Vec3 best = p;
        const int limit = std::max(dim_[0], std::max(dim_[1], dim_[2]));
        for (int r = 0; r <= limit; ++r) {
            for (int x = c[0] - r; x <= c[0] + r; ++x) {
                if (x < 0 || x >= dim_[0]) continue;
                for (int y = c[1] - r; y <= c[1] + r; ++y) {
                    if (y < 0 || y >= dim_[1]) continue;
                    for (int z = c[2] - r; z <= c[2] + r; ++z) {
                        if (z < 0 || z >= dim_[2]) continue;
                        if (r > 0 && std::abs(x - c[0]) != r && std::abs(y - c[1]) != r &&
                            std::abs(z - c[2]) != r) {
                            continue;  // 只扫壳层
                        }
                        for (std::uint32_t id : cells_[index(x, y, z)]) {
                            const RemeshFace& f = tris_[id];
                            const Vec3 q = closest_point_on_triangle(p, (*pos_)[f[0]], (*pos_)[f[1]],
                                                                     (*pos_)[f[2]]);
                            const double d2 = (q - p).dot(q - p);
                            if (d2 < best2) {
                                best2 = d2;
                                best = q;
                            }
                        }
                    }
                }
            }
            const double reach = static_cast<double>(r) * cell_;
            if (best2 < 1e299 && reach * reach >= best2) break;
        }
        return best;
    }

private:
    [[nodiscard]] std::array<int, 3> cell_of(const Vec3& p) const {
        const Vec3 d = p - origin_;
        std::array<int, 3> out{};
        for (std::size_t k = 0; k < 3; ++k) {
            const int v = static_cast<int>(std::floor(d[k] / cell_));
            out[k] = std::min(std::max(v, 0), dim_[k] - 1);
        }
        return out;
    }

    [[nodiscard]] std::size_t index(int x, int y, int z) const {
        return (static_cast<std::size_t>(x) * static_cast<std::size_t>(dim_[1]) +
                static_cast<std::size_t>(y)) *
                   static_cast<std::size_t>(dim_[2]) +
               static_cast<std::size_t>(z);
    }

    const std::vector<Vec3>* pos_ = nullptr;
    std::vector<RemeshFace> tris_;
    std::vector<std::vector<std::uint32_t>> cells_;
    Vec3 origin_{};
    double cell_ = 1.0;
    std::array<int, 3> dim_{1, 1, 1};
};

struct RemeshAdjacency {
    std::vector<std::vector<std::uint32_t>> neighbors;     // 去重、升序
    std::vector<std::vector<std::uint32_t>> vertex_faces;  // 顶点 → 邻接面
    std::vector<bool> boundary;
    std::vector<std::array<std::uint32_t, 2>> edges;
    std::vector<std::uint32_t> edge_face_count;  // 1 = 边界，2 = 流形内边
};

[[nodiscard]] inline bool has_edge(const RemeshAdjacency& adj, std::uint32_t a, std::uint32_t b) {
    return std::binary_search(adj.neighbors[a].begin(), adj.neighbors[a].end(), b);
}

inline RemeshAdjacency build_adjacency(std::size_t vertex_count, const std::vector<RemeshFace>& faces) {
    RemeshAdjacency adj;
    adj.neighbors.assign(vertex_count, {});
    adj.vertex_faces.assign(vertex_count, {});
    adj.boundary.assign(vertex_count, false);
    std::unordered_map<std::uint64_t, std::uint32_t> ids;
    ids.reserve(faces.size() * 3);
    for (std::uint32_t fi = 0; fi < faces.size(); ++fi) {
        const RemeshFace& f = faces[fi];
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t a = f[static_cast<std::size_t>(k)];
            const std::uint32_t b = f[static_cast<std::size_t>((k + 1) % 3)];
            if (a == b) continue;
            adj.vertex_faces[a].push_back(fi);
            adj.neighbors[a].push_back(b);
            adj.neighbors[b].push_back(a);
            const std::uint64_t key = (static_cast<std::uint64_t>(std::min(a, b)) << 32) | std::max(a, b);
            const auto it = ids.find(key);
            if (it == ids.end()) {
                ids.emplace(key, static_cast<std::uint32_t>(adj.edges.size()));
                adj.edges.push_back({std::min(a, b), std::max(a, b)});
                adj.edge_face_count.push_back(1);
            } else {
                ++adj.edge_face_count[it->second];
            }
        }
    }
    for (std::size_t e = 0; e < adj.edges.size(); ++e) {
        if (adj.edge_face_count[e] == 1) {
            adj.boundary[adj.edges[e][0]] = true;
            adj.boundary[adj.edges[e][1]] = true;
        }
    }
    for (std::vector<std::uint32_t>& n : adj.neighbors) {
        std::sort(n.begin(), n.end());
        n.erase(std::unique(n.begin(), n.end()), n.end());
    }
    return adj;
}

inline void compact(std::vector<Vec3>& pos, std::vector<RemeshFace>& faces) {
    faces.erase(std::remove_if(faces.begin(), faces.end(),
                              [](const RemeshFace& f) {
                                  return f[0] == f[1] || f[1] == f[2] || f[0] == f[2];
                              }),
                faces.end());
    std::vector<std::uint32_t> remap(pos.size(), 0xffffffffu);
    std::vector<Vec3> kept;
    kept.reserve(pos.size());
    for (RemeshFace& f : faces) {
        for (std::uint32_t& idx : f) {
            if (remap[idx] == 0xffffffffu) {
                remap[idx] = static_cast<std::uint32_t>(kept.size());
                kept.push_back(pos[idx]);
            }
            idx = remap[idx];
        }
    }
    pos = std::move(kept);
}

}  // namespace detail

// ---------------------------------------------------------------------------
// 主入口
// ---------------------------------------------------------------------------

inline RemeshResult remesh_isotropic(const Mesh3& input, double target_edge_length,
                                    const RemeshOptions& options = {}) {
    RemeshResult result;
    result.target_edge_length = target_edge_length;
    std::vector<Vec3> pos = input.positions;
    std::vector<detail::RemeshFace> faces;
    for (std::size_t t = 0; t < input.triangle_count(); ++t) {
        const std::uint32_t a = input.indices[t * 3], b = input.indices[t * 3 + 1],
                            c = input.indices[t * 3 + 2];
        if (a >= pos.size() || b >= pos.size() || c >= pos.size()) continue;
        if (a == b || b == c || a == c) continue;
        faces.push_back({a, b, c});
    }
    if (!(target_edge_length > 0.0) || faces.empty()) {
        result.mesh = input;
        return result;
    }

    detail::SurfaceProjector projector;
    if (options.project) projector.build(pos, faces);

    const double L = target_edge_length;
    const double hi_len = options.split_ratio * L;
    const double lo_len = options.collapse_ratio * L;
    const double min_area = 1e-10 * L * L;

    for (int iter = 0; iter < std::max(0, options.iterations); ++iter) {
        // ---- split：长边插中点，按被切边数 1/2/3 分别裂成 2/3/4 个三角形 ----
        {
            std::unordered_map<std::uint64_t, std::uint32_t> mids;
            std::vector<detail::RemeshFace> out;
            out.reserve(faces.size() * 2);
            for (const detail::RemeshFace& f : faces) {
                std::uint32_t mid[3] = {0xffffffffu, 0xffffffffu, 0xffffffffu};
                int cut = 0;
                for (int k = 0; k < 3; ++k) {
                    const std::uint32_t a = f[static_cast<std::size_t>(k)];
                    const std::uint32_t b = f[static_cast<std::size_t>((k + 1) % 3)];
                    if ((pos[b] - pos[a]).length() <= hi_len) continue;
                    const std::uint64_t key =
                        (static_cast<std::uint64_t>(std::min(a, b)) << 32) | std::max(a, b);
                    const auto it = mids.find(key);
                    if (it != mids.end()) {
                        mid[k] = it->second;
                    } else {
                        mid[k] = static_cast<std::uint32_t>(pos.size());
                        pos.push_back((pos[a] + pos[b]) * 0.5);
                        mids.emplace(key, mid[k]);
                    }
                    ++cut;
                }
                const std::uint32_t v0 = f[0], v1 = f[1], v2 = f[2];
                const std::uint32_t m01 = mid[0], m12 = mid[1], m20 = mid[2];
                if (cut == 0) {
                    out.push_back(f);
                } else if (cut == 1) {
                    if (m01 != 0xffffffffu) {
                        out.push_back({v0, m01, v2});
                        out.push_back({m01, v1, v2});
                    } else if (m12 != 0xffffffffu) {
                        out.push_back({v0, v1, m12});
                        out.push_back({v0, m12, v2});
                    } else {
                        out.push_back({v0, v1, m20});
                        out.push_back({m20, v1, v2});
                    }
                } else if (cut == 2) {
                    if (m01 == 0xffffffffu) {
                        out.push_back({v0, v1, m12});
                        out.push_back({v0, m12, m20});
                        out.push_back({m20, m12, v2});
                    } else if (m12 == 0xffffffffu) {
                        out.push_back({v1, v2, m20});
                        out.push_back({v1, m20, m01});
                        out.push_back({m01, m20, v0});
                    } else {
                        out.push_back({v2, v0, m01});
                        out.push_back({v2, m01, m12});
                        out.push_back({m12, m01, v1});
                    }
                } else {
                    out.push_back({v0, m01, m20});
                    out.push_back({m01, v1, m12});
                    out.push_back({m20, m12, v2});
                    out.push_back({m01, m12, m20});
                }
            }
            result.splits += out.size() > faces.size() ? out.size() - faces.size() : 0;
            faces = std::move(out);
        }

        detail::RemeshAdjacency adj = detail::build_adjacency(pos.size(), faces);

        // ---- collapse：短边折叠。要求内边、非边界顶点、两个端点无公共邻点以外的共享 ----
        {
            std::vector<std::uint32_t> redirect(pos.size());
            for (std::uint32_t i = 0; i < redirect.size(); ++i) redirect[i] = i;
            for (std::size_t e = 0; e < adj.edges.size(); ++e) {
                if (adj.edge_face_count[e] != 2) continue;
                std::uint32_t a = adj.edges[e][0], b = adj.edges[e][1];
                while (redirect[a] != a) a = redirect[a] = redirect[redirect[a]];
                while (redirect[b] != b) b = redirect[b] = redirect[redirect[b]];
                if (a == b) continue;
                if (options.boundary_fixed && (adj.boundary[a] || adj.boundary[b])) continue;
                if ((pos[b] - pos[a]).length() >= lo_len) continue;
                if (adj.neighbors[a].size() <= 3 || adj.neighbors[b].size() <= 3) continue;
                // link condition：公共邻点只能是这条边的两个对顶点。
                std::vector<std::uint32_t> common;
                std::set_intersection(adj.neighbors[a].begin(), adj.neighbors[a].end(),
                                      adj.neighbors[b].begin(), adj.neighbors[b].end(),
                                      std::back_inserter(common));
                if (common.size() != 2) continue;
                // 不翻面：a 的每个邻面上把 a 换成 b 后，法线方向不能反、面积不能塌。
                bool ok = true;
                for (std::uint32_t fi : adj.vertex_faces[a]) {
                    const detail::RemeshFace& f = faces[fi];
                    Vec3 p[3] = {pos[f[0]], pos[f[1]], pos[f[2]]};
                    const Vec3 ref = cross(p[1] - p[0], p[2] - p[0]);
                    for (int k = 0; k < 3; ++k) {
                        if (f[static_cast<std::size_t>(k)] == a) p[k] = pos[b];
                    }
                    const Vec3 now = cross(p[1] - p[0], p[2] - p[0]);
                    if (!(now.length() > min_area) || now.dot(ref) <= 0.0) {
                        ok = false;
                        break;
                    }
                }
                if (!ok) continue;
                redirect[a] = b;
                ++result.collapses;
            }
            bool changed = false;
            for (std::size_t i = 0; i < redirect.size(); ++i) {
                if (redirect[i] != i) changed = true;
            }
            if (changed) {
                for (detail::RemeshFace& f : faces) {
                    for (std::uint32_t& idx : f) {
                        while (redirect[idx] != idx) idx = redirect[idx];
                    }
                }
                detail::compact(pos, faces);
            }
        }

        adj = detail::build_adjacency(pos.size(), faces);

        // ---- flip：valence 偏离 6 的总能量下降才翻，且两个新面都不能退化/反绕 ----
        // 两阶段：先在只读邻接上收集候选，再只应用"面互不重叠"的那批 ——
        // 边翻完后邻接立刻失效，边算边改会让 valence 判定读到过时数据。
        {
            struct Flip {
                std::uint32_t a, b, c, d, f0, f1;
            };
            std::vector<Flip> candidates;
            const auto valence = [&adj](std::uint32_t v) {
                return static_cast<double>(adj.neighbors[v].size());
            };
            for (std::size_t e = 0; e < adj.edges.size(); ++e) {
                if (adj.edge_face_count[e] != 2) continue;
                const std::uint32_t a = adj.edges[e][0], b = adj.edges[e][1];
                if (options.boundary_fixed && (adj.boundary[a] || adj.boundary[b])) continue;

                // 从 a 的邻面里挑恰含 {a,b} 的两个，剩下那个顶点就是对顶点。
                std::uint32_t f[2] = {0xffffffffu, 0xffffffffu};
                std::uint32_t opposite[2] = {0xffffffffu, 0xffffffffu};
                int found = 0;
                for (std::uint32_t fi : adj.vertex_faces[a]) {
                    const detail::RemeshFace& face = faces[fi];
                    const bool has_b = face[0] == b || face[1] == b || face[2] == b;
                    if (!has_b) continue;
                    if (found >= 2) break;
                    for (std::uint32_t v : face) {
                        if (v != a && v != b) opposite[found] = v;
                    }
                    f[found] = fi;
                    ++found;
                }
                if (found != 2) continue;
                const std::uint32_t c = opposite[0], d = opposite[1];
                if (c == d || detail::has_edge(adj, c, d)) continue;

                const double before = std::pow(valence(a) - 6.0, 2) + std::pow(valence(b) - 6.0, 2) +
                                      std::pow(valence(c) - 6.0, 2) + std::pow(valence(d) - 6.0, 2);
                const double after = std::pow(valence(a) - 7.0, 2) + std::pow(valence(b) - 7.0, 2) +
                                     std::pow(valence(c) - 5.0, 2) + std::pow(valence(d) - 5.0, 2);
                if (!(after < before - 1e-12)) continue;

                const Vec3 n0 = cross(pos[faces[f[0]][1]] - pos[faces[f[0]][0]],
                                      pos[faces[f[0]][2]] - pos[faces[f[0]][0]]);
                const Vec3 n1 = cross(pos[faces[f[1]][1]] - pos[faces[f[1]][0]],
                                      pos[faces[f[1]][2]] - pos[faces[f[1]][0]]);
                if (n0.dot(n1) <= 0.0) continue;  // 本来就不是同向共面片，翻它没意义
                const Vec3 q0 = cross(pos[d] - pos[a], pos[c] - pos[a]);
                const Vec3 q1 = cross(pos[c] - pos[b], pos[d] - pos[b]);
                if (!(q0.length() > min_area) || !(q1.length() > min_area)) continue;
                if (q0.dot(n0) <= 0.0 || q1.dot(n0) <= 0.0) continue;
                candidates.push_back(Flip{a, b, c, d, f[0], f[1]});
            }
            std::vector<bool> used(faces.size(), false);
            for (const Flip& flip : candidates) {
                if (used[flip.f0] || used[flip.f1]) continue;
                // 保持绕序：(a,c,d) 与 (b,d,c) → (a,d,c) 与 (b,c,d)。
                faces[flip.f0] = {flip.a, flip.d, flip.c};
                faces[flip.f1] = {flip.b, flip.c, flip.d};
                used[flip.f0] = true;
                used[flip.f1] = true;
                ++result.flips;
            }
        }

        // ---- relax：切向 Laplacian + 投影 ----
        if (options.relax_steps > 0) {
            adj = detail::build_adjacency(pos.size(), faces);
            std::vector<Vec3> normals(pos.size(), Vec3{0.0, 0.0, 0.0});
            for (const detail::RemeshFace& f : faces) {
                const Vec3 n = cross(pos[f[1]] - pos[f[0]], pos[f[2]] - pos[f[0]]);
                for (std::uint32_t v : f) normals[v] = normals[v] + n;
            }
            for (int step = 0; step < options.relax_steps; ++step) {
                std::vector<Vec3> next = pos;
                for (std::size_t v = 0; v < pos.size(); ++v) {
                    if (adj.neighbors[v].empty()) continue;
                    if (options.boundary_fixed && adj.boundary[v]) continue;
                    Vec3 centroid{0.0, 0.0, 0.0};
                    for (std::uint32_t n : adj.neighbors[v]) centroid = centroid + pos[n];
                    centroid = centroid * (1.0 / static_cast<double>(adj.neighbors[v].size()));
                    Vec3 delta = centroid - pos[v];
                    const double len = normals[v].length();
                    if (len > 0.0) {
                        const Vec3 nrm = normals[v] * (1.0 / len);
                        delta = delta - nrm * delta.dot(nrm);  // 去掉法向分量 → 只沿切向滑
                    }
                    next[v] = pos[v] + delta * options.relax_lambda;
                }
                pos = std::move(next);
                if (options.project) {
                    for (std::size_t v = 0; v < pos.size(); ++v) {
                        if (options.boundary_fixed && adj.boundary[v]) continue;
                        pos[v] = projector.project(pos[v]);
                    }
                }
            }
        }
    }

    result.mesh.positions = std::move(pos);
    result.mesh.indices.reserve(faces.size() * 3);
    for (const detail::RemeshFace& f : faces) {
        result.mesh.add_triangle(f[0], f[1], f[2]);
    }
    return result;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_REMESH_HPP
