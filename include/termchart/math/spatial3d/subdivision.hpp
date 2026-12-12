// subdivision.hpp —— 细分曲面：Loop / Catmull-Clark（header-only）
//
// Mesh3 只有三角面，所以：
//   · `loop_subdivide` 是标准 Loop（三角网格的正牌细分）；
//   · `catmull_clark_subdivide` 在三角网格上按 CC 的顶点/边/面点规则做一次
//     1→3 四边形化再三角化（CC 的标准形式是四边形网格；三角网格上这是等价
//     推广，产出比 Loop 更"方"的表面）。
// 不做蝴蝶细分：它的优势在带尖特征的插值型细分，而这里没有特征边标注机制，
// 按普通边用蝴蝶权重反而会产生过冲。
#ifndef TERMCHART_MATH_SPATIAL3D_SUBDIVISION_HPP
#define TERMCHART_MATH_SPATIAL3D_SUBDIVISION_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 无向边 → 边下标；同时收集每条边的两个端点与"对顶点"（用于 Loop 边点）。
struct EdgeTable {
    std::vector<std::pair<std::uint32_t, std::uint32_t>> ends;
    std::unordered_map<std::uint64_t, std::uint32_t> index;
    std::vector<std::vector<std::uint32_t>> opposite;  // 边 → 对顶点（三角网格通常 2 个）
};

inline EdgeTable build_edge_table(const Mesh3& mesh) {
    EdgeTable t;
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            std::uint32_t a = v[k];
            std::uint32_t b = v[(k + 1) % 3];
            if (a > b) std::swap(a, b);
            const std::uint64_t key = (static_cast<std::uint64_t>(a) << 32) | b;
            auto it = t.index.find(key);
            std::uint32_t ei;
            if (it == t.index.end()) {
                ei = static_cast<std::uint32_t>(t.ends.size());
                t.index.emplace(key, ei);
                t.ends.emplace_back(a, b);
                t.opposite.emplace_back();
            } else {
                ei = it->second;
            }
            t.opposite[ei].push_back(v[(k + 2) % 3]);
        }
    }
    return t;
}

}  // namespace detail

// 一轮 Loop 细分（1→4）。边界边/边界顶点用边界规则，内部点用 Loop 权重。
[[nodiscard]] inline Mesh3 loop_subdivide(const Mesh3& mesh) {
    Mesh3 out;
    const std::size_t nv = mesh.positions.size();
    const auto edges = detail::build_edge_table(mesh);

    // 顶点邻接（一次扫面）。
    std::vector<std::vector<std::uint32_t>> adj(nv);
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            adj[v[k]].push_back(v[(k + 1) % 3]);
            adj[v[k]].push_back(v[(k + 2) % 3]);
        }
    }
    for (auto& list : adj) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }

    // 边界顶点集合：只出现在一条边上的顶点。
    std::vector<std::uint32_t> boundary_degree(nv, 0);
    for (std::size_t i = 0; i < edges.ends.size(); ++i) {
        const auto& e = edges.ends[i];
        if (edges.opposite[i].size() == 1) {
            ++boundary_degree[e.first];
            ++boundary_degree[e.second];
        }
    }

    out.positions.resize(nv);
    for (std::uint32_t v = 0; v < nv; ++v) {
        const std::size_t n = adj[v].size();
        if (boundary_degree[v] > 0 || n < 3) {
            // 边界：3/4 v + 1/8(两个边界邻居)；退化点原样保留。
            Vec3 sum{0.0, 0.0, 0.0};
            int cnt = 0;
            for (std::uint32_t nb : adj[v]) {
                if (boundary_degree[nb] > 0 && cnt < 2) {
                    sum = sum + mesh.positions[nb];
                    ++cnt;
                }
            }
            out.positions[v] = (cnt == 2) ? mesh.positions[v] * 0.75 + sum * 0.125 : mesh.positions[v];
            continue;
        }
        // 内部：β = (1/n)(5/8 − (3/8 + 1/4·cos(2π/n))²)，经典 Loop 权。
        const double nd = static_cast<double>(n);
        const double c = 3.0 / 8.0 + 0.25 * std::cos(6.283185307179586 / nd);
        const double beta = (5.0 / 8.0 - c * c) / nd;
        Vec3 sum{0.0, 0.0, 0.0};
        for (std::uint32_t nb : adj[v]) sum = sum + mesh.positions[nb];
        out.positions[v] = mesh.positions[v] * (1.0 - nd * beta) + sum * beta;
    }

    // 边点：内部 3/8(a+b) + 1/8(c+d)；边界取中点。
    std::vector<std::uint32_t> edge_vertex(edges.ends.size());
    for (std::size_t e = 0; e < edges.ends.size(); ++e) {
        const auto& [a, b] = edges.ends[e];
        const auto& opp = edges.opposite[e];
        Vec3 p;
        if (opp.size() >= 2) {
            p = (mesh.positions[a] + mesh.positions[b]) * 0.375 +
                (mesh.positions[opp[0]] + mesh.positions[opp[1]]) * 0.125;
        } else {
            p = (mesh.positions[a] + mesh.positions[b]) * 0.5;
        }
        edge_vertex[e] = static_cast<std::uint32_t>(out.positions.size());
        out.positions.push_back(p);
    }

    // 每个三角形 1→4：角点 + 三条边点。
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        std::uint32_t em[3];
        for (int k = 0; k < 3; ++k) {
            std::uint32_t a = v[k];
            std::uint32_t b = v[(k + 1) % 3];
            if (a > b) std::swap(a, b);
            em[k] = edge_vertex[edges.index.at((static_cast<std::uint64_t>(a) << 32) | b)];
        }
        out.add_triangle(v[0], em[0], em[2]);
        out.add_triangle(v[1], em[1], em[0]);
        out.add_triangle(v[2], em[2], em[1]);
        out.add_triangle(em[0], em[1], em[2]);
    }
    return out;
}

// 一轮 Catmull-Clark（三角网格版）：面点=重心、边点=边中点、顶点=(F + 2R + (n−3)v)/n，
// 每个三角形拆成 3 个四边形再各三角化成 2 个三角形（1→6）。
[[nodiscard]] inline Mesh3 catmull_clark_subdivide(const Mesh3& mesh) {
    Mesh3 out;
    const std::size_t nv = mesh.positions.size();
    const std::size_t faces = mesh.indices.size() / 3;
    const auto edges = detail::build_edge_table(mesh);

    // 面点。
    std::vector<std::uint32_t> face_point(faces);
    out.positions.resize(nv);
    for (std::size_t f = 0; f < faces; ++f) {
        const Vec3 c = (mesh.positions[mesh.indices[f * 3]] + mesh.positions[mesh.indices[f * 3 + 1]] +
                        mesh.positions[mesh.indices[f * 3 + 2]]) *
                       (1.0 / 3.0);
        face_point[f] = static_cast<std::uint32_t>(out.positions.size());
        out.positions.push_back(c);
    }
    // 边点 = 中点。
    std::vector<std::uint32_t> edge_point(edges.ends.size());
    for (std::size_t e = 0; e < edges.ends.size(); ++e) {
        edge_point[e] = static_cast<std::uint32_t>(out.positions.size());
        out.positions.push_back((mesh.positions[edges.ends[e].first] + mesh.positions[edges.ends[e].second]) * 0.5);
    }

    // 顶点更新：F = 相邻面点均值，R = 相邻边点均值。
    std::vector<Vec3> face_sum(nv, Vec3{0.0, 0.0, 0.0});
    std::vector<Vec3> edge_sum(nv, Vec3{0.0, 0.0, 0.0});
    std::vector<std::uint32_t> face_deg(nv, 0);
    std::vector<std::uint32_t> edge_deg(nv, 0);
    for (std::size_t f = 0; f < faces; ++f) {
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t v = mesh.indices[f * 3 + static_cast<std::size_t>(k)];
            face_sum[v] = face_sum[v] + out.positions[face_point[f]];
            ++face_deg[v];
        }
    }
    for (std::size_t e = 0; e < edges.ends.size(); ++e) {
        const std::uint32_t a = edges.ends[e].first;
        const std::uint32_t b = edges.ends[e].second;
        edge_sum[a] = edge_sum[a] + out.positions[edge_point[e]];
        edge_sum[b] = edge_sum[b] + out.positions[edge_point[e]];
        ++edge_deg[a];
        ++edge_deg[b];
    }
    for (std::uint32_t v = 0; v < nv; ++v) {
        const double n = static_cast<double>(face_deg[v]);
        if (n < 3.0 || edge_deg[v] == 0) {
            out.positions[v] = mesh.positions[v];
            continue;
        }
        const Vec3 F = face_sum[v] * (1.0 / std::max(1.0, n));
        const Vec3 R = edge_sum[v] * (1.0 / static_cast<double>(edge_deg[v]));
        out.positions[v] = (F + R * 2.0 + mesh.positions[v] * (n - 3.0)) * (1.0 / n);
    }

    // 每三角形 → 3 个四边形 (v, e_k, face, e_{k-1}) → 各 2 个三角形。
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        std::uint32_t em[3];
        for (int k = 0; k < 3; ++k) {
            std::uint32_t a = v[k];
            std::uint32_t b = v[(k + 1) % 3];
            if (a > b) std::swap(a, b);
            em[k] = edge_point[edges.index.at((static_cast<std::uint64_t>(a) << 32) | b)];
        }
        const std::uint32_t fp = face_point[f];
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t corner = v[k];
            const std::uint32_t e_next = em[k];             // v[k] → v[k+1]
            const std::uint32_t e_prev = em[(k + 2) % 3];   // v[k-1] → v[k]
            // 四边形 corner → e_next → face → e_prev，绕序与三角形一致。
            out.add_triangle(corner, e_next, fp);
            out.add_triangle(corner, fp, e_prev);
        }
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SUBDIVISION_HPP
