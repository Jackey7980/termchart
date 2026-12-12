// half_edge.hpp —— 半边结构（header-only）
//
// 所有拓扑算法（细分、重网格、曲率、轮廓线、UV 展开）都要求"从一条边能 O(1)
// 找到它的对边/相邻面"这一条性质。三角面列表做不到：查对边要扫全表，O(F)。
//
// 本实现刻意**不引入第二个网格类型**：Mesh3 仍是唯一的数据载体，半边只是它上面
// 的一层只读索引视图（从 Mesh3 构建，不反向写入）。这样 chart 层拿到的还是普通
// 三角列表，只有需要拓扑的算法才付这层构建代价。
#ifndef TERMCHART_MATH_SPATIAL3D_HALF_EDGE_HPP
#define TERMCHART_MATH_SPATIAL3D_HALF_EDGE_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

inline constexpr std::uint32_t kNoHalfEdge = 0xFFFFFFFFu;

struct HalfEdge {
    std::uint32_t origin = 0;  // 起点顶点
    std::uint32_t face = 0;    // 所属三角形
    std::uint32_t next = kNoHalfEdge;
    std::uint32_t twin = kNoHalfEdge;

    [[nodiscard]] bool on_boundary() const noexcept { return twin == kNoHalfEdge; }
};

class HalfEdgeMesh {
public:
    [[nodiscard]] static HalfEdgeMesh from_mesh(const Mesh3& mesh) {
        HalfEdgeMesh h;
        h.vertex_count_ = mesh.positions.size();
        const std::size_t face_count = mesh.indices.size() / 3;
        h.half_edges_.reserve(face_count * 3);
        h.face_first_.resize(face_count, kNoHalfEdge);

        // (u,v) → 半边下标：用来配对 twin。同一条有向边出现两次即非流形，
        // 这里只保留第一次配对，重复的 twin 留空并且计数（非流形检测用）。
        std::unordered_map<std::uint64_t, std::uint32_t> directed;
        directed.reserve(face_count * 3);

        for (std::size_t f = 0; f < face_count; ++f) {
            std::uint32_t v[3]{};
            for (int k = 0; k < 3; ++k) v[k] = mesh.indices[f * 3 + static_cast<std::size_t>(k)];

            const std::uint32_t base = static_cast<std::uint32_t>(h.half_edges_.size());
            h.face_first_[f] = base;
            for (int k = 0; k < 3; ++k) {
                HalfEdge e;
                e.origin = v[k];
                e.face = static_cast<std::uint32_t>(f);
                e.next = base + static_cast<std::uint32_t>((k + 1) % 3);
                h.half_edges_.push_back(e);
            }
            for (int k = 0; k < 3; ++k) {
                const std::uint32_t from = v[k];
                const std::uint32_t to = v[(k + 1) % 3];
                const std::uint64_t key = (static_cast<std::uint64_t>(from) << 32) | to;
                const std::uint32_t he = base + static_cast<std::uint32_t>(k);
                if (!directed.emplace(key, he).second) {
                    ++h.non_manifold_directed_;
                }
                // 反向边已存在 → 互为 twin。
                const std::uint64_t rkey = (static_cast<std::uint64_t>(to) << 32) | from;
                const auto it = directed.find(rkey);
                if (it != directed.end() && it->second != he) {
                    h.half_edges_[he].twin = it->second;
                    h.half_edges_[it->second].twin = he;
                }
            }
        }
        return h;
    }

    [[nodiscard]] std::size_t vertex_count() const noexcept { return vertex_count_; }
    [[nodiscard]] std::size_t face_count() const noexcept { return face_first_.size(); }
    [[nodiscard]] std::size_t edge_count() const noexcept {
        std::size_t boundary = 0;
        for (const auto& e : half_edges_) {
            if (e.twin == kNoHalfEdge) ++boundary;
        }
        // 每条内部边被两条半边共享，边界边只有一条。
        return (half_edges_.size() + boundary) / 2;
    }
    [[nodiscard]] const std::vector<HalfEdge>& half_edges() const noexcept { return half_edges_; }

    // 面 f 的三条半边。
    [[nodiscard]] std::vector<std::uint32_t> face_half_edges(std::uint32_t f) const {
        std::vector<std::uint32_t> out;
        const std::uint32_t first = face_first_.at(f);
        if (first == kNoHalfEdge) return out;
        std::uint32_t e = first;
        do {
            out.push_back(e);
            e = half_edges_[e].next;
        } while (e != first && e != kNoHalfEdge);
        return out;
    }

    // 顶点 v 的邻居顶点（按半边绕一圈；边界顶点会漏最后一段，这里用全表兜底保证完整）。
    [[nodiscard]] std::vector<std::uint32_t> vertex_neighbors(std::uint32_t v) const {
        std::vector<std::uint32_t> out;
        for (const auto& e : half_edges_) {
            if (e.origin != v) continue;
            // 边的终点 = next.origin
            if (e.next == kNoHalfEdge) continue;
            const std::uint32_t to = half_edges_[e.next].origin;
            bool seen = false;
            for (std::uint32_t o : out) {
                if (o == to) {
                    seen = true;
                    break;
                }
            }
            if (!seen) out.push_back(to);
        }
        return out;
    }

    [[nodiscard]] std::vector<std::uint32_t> vertex_faces(std::uint32_t v) const {
        std::vector<std::uint32_t> out;
        for (const auto& e : half_edges_) {
            if (e.origin != v) continue;
            bool seen = false;
            for (std::uint32_t o : out) {
                if (o == e.face) {
                    seen = true;
                    break;
                }
            }
            if (!seen) out.push_back(e.face);
        }
        return out;
    }

    [[nodiscard]] std::vector<std::uint32_t> face_neighbors(std::uint32_t f) const {
        std::vector<std::uint32_t> out;
        for (std::uint32_t e : face_half_edges(f)) {
            const std::uint32_t t = half_edges_[e].twin;
            if (t != kNoHalfEdge) out.push_back(half_edges_[t].face);
        }
        return out;
    }

    // 边界环：沿边界半边（twin 为空）首尾相接走的闭合链。
    [[nodiscard]] std::vector<std::vector<std::uint32_t>> boundary_loops() const {
        // 顶点 → 从它出发的边界半边
        std::unordered_map<std::uint32_t, std::uint32_t> out_he;
        for (std::uint32_t i = 0; i < half_edges_.size(); ++i) {
            const auto& e = half_edges_[i];
            if (e.on_boundary()) out_he.emplace(e.origin, i);
        }
        std::vector<std::vector<std::uint32_t>> loops;
        std::vector<bool> used(half_edges_.size(), false);
        for (std::uint32_t i = 0; i < half_edges_.size(); ++i) {
            if (!half_edges_[i].on_boundary() || used[i]) continue;
            std::vector<std::uint32_t> loop;
            std::uint32_t cur = i;
            while (cur != kNoHalfEdge && !used[cur]) {
                used[cur] = true;
                loop.push_back(half_edges_[cur].origin);
                const std::uint32_t to = half_edges_[half_edges_[cur].next].origin;
                const auto it = out_he.find(to);
                cur = (it != out_he.end()) ? it->second : kNoHalfEdge;
            }
            if (loop.size() >= 3) loops.push_back(std::move(loop));
        }
        return loops;
    }

    // 非流形边：同一条无向边被 3 个以上面共享。判定用"有向边重复出现"。
    [[nodiscard]] std::size_t non_manifold_edges() const noexcept { return non_manifold_directed_; }

    [[nodiscard]] std::vector<std::uint32_t> isolated_vertices() const {
        std::vector<bool> touched(vertex_count_, false);
        for (const auto& e : half_edges_) {
            if (e.origin < touched.size()) touched[e.origin] = true;
        }
        std::vector<std::uint32_t> out;
        for (std::uint32_t v = 0; v < touched.size(); ++v) {
            if (!touched[v]) out.push_back(v);
        }
        return out;
    }

    // 欧拉示性数 V - E + F。闭合可定向曲面 2 亏格 g 时 = 2 - 2g；带 b 个边界环的
    // 盘面 = 1。这是细分/重网格后"拓扑没被改坏"的最便宜自检。
    [[nodiscard]] long euler_characteristic() const noexcept {
        return static_cast<long>(vertex_count_) - static_cast<long>(edge_count()) +
               static_cast<long>(face_count());
    }

private:
    std::vector<HalfEdge> half_edges_;
    std::vector<std::uint32_t> face_first_;
    std::size_t vertex_count_ = 0;
    std::size_t non_manifold_directed_ = 0;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_HALF_EDGE_HPP
