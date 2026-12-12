// spatial_hash.hpp —— 均匀网格空间哈希（header-only）
//
// 适用：点密度**近似均匀**的粒子/点云邻域查询。密度差异大时（聚簇）均匀网格
// 会退化（多数点挤在一个格子里），那种情况该用 `kd_tree.hpp`——这是刻意的分工，
// 两个实现各有明确适用面，不做"自适应网格"折中。
//
// 实现：`unordered_map<cell_key, vector<index>>`，cell 边长固定。
#ifndef TERMCHART_MATH_SPATIAL3D_SPATIAL_HASH_HPP
#define TERMCHART_MATH_SPATIAL3D_SPATIAL_HASH_HPP

#include <cmath>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

class SpatialHash {
public:
    explicit SpatialHash(double cell_size) noexcept
        : inv_cell_(cell_size > 1e-9 ? 1.0 / cell_size : 1.0) {}

    [[nodiscard]] double cell_size() const noexcept { return 1.0 / inv_cell_; }
    [[nodiscard]] std::size_t size() const noexcept { return positions_.size(); }

    void clear() noexcept {
        cells_.clear();
        positions_.clear();
    }

    void reserve(std::size_t n) {
        positions_.reserve(n);
        cells_.reserve(n / 4 + 1);
    }

    // 插入并返回索引（索引即插入顺序，供调用方关联自己的数据）。
    std::uint32_t insert(const Vec3& p) {
        const auto idx = static_cast<std::uint32_t>(positions_.size());
        positions_.push_back(p);
        cells_[key(cell_of(p))].push_back(idx);
        return idx;
    }

    void build(std::span<const Vec3> points) {
        clear();
        reserve(points.size());
        for (const Vec3& p : points) insert(p);
    }

    // 半径查询：返回所有满足 |p - q| <= radius 的索引。半径较大时自动扩大扫描格数。
    [[nodiscard]] std::vector<std::uint32_t> query_radius(const Vec3& q, double radius) const {
        std::vector<std::uint32_t> out;
        if (!(radius > 0.0)) return out;
        const double r2 = radius * radius;
        const int span = static_cast<int>(std::ceil(radius * inv_cell_));
        const auto base = cell_of(q);
        for (int dz = -span; dz <= span; ++dz) {
            for (int dy = -span; dy <= span; ++dy) {
                for (int dx = -span; dx <= span; ++dx) {
                    const Cell c{base.x + dx, base.y + dy, base.z + dz};
                    const auto it = cells_.find(key(c));
                    if (it == cells_.end()) continue;
                    for (std::uint32_t idx : it->second) {
                        const Vec3 d = positions_[idx] - q;
                        if (d.dot(d) <= r2) out.push_back(idx);
                    }
                }
            }
        }
        return out;
    }

    // 最近邻（半径内），r2 由调用方给出上界以提前剪枝；无命中返回 -1。
    [[nodiscard]] std::int64_t query_nearest(const Vec3& q, double max_radius) const {
        std::int64_t best = -1;
        double best_d2 = max_radius * max_radius;
        const int span = static_cast<int>(std::ceil(max_radius * inv_cell_));
        const auto base = cell_of(q);
        for (int dz = -span; dz <= span; ++dz) {
            for (int dy = -span; dy <= span; ++dy) {
                for (int dx = -span; dx <= span; ++dx) {
                    const Cell c{base.x + dx, base.y + dy, base.z + dz};
                    const auto it = cells_.find(key(c));
                    if (it == cells_.end()) continue;
                    for (std::uint32_t idx : it->second) {
                        const Vec3 d = positions_[idx] - q;
                        const double d2 = d.dot(d);
                        if (d2 < best_d2) {
                            best_d2 = d2;
                            best = idx;
                        }
                    }
                }
            }
        }
        return best;
    }

    // 去重：合并同一格内距离 <= tol 的点，返回每个原始点的"代表点索引"。
    [[nodiscard]] std::vector<std::uint32_t> dedupe(double tol) const {
        std::vector<std::uint32_t> rep(positions_.size());
        std::vector<bool> used(positions_.size(), false);
        for (std::uint32_t i = 0; i < positions_.size(); ++i) {
            if (used[i]) {
                rep[i] = rep[rep[i]];  // 已归并：跟随到代表
                continue;
            }
            rep[i] = i;
            used[i] = true;
            for (std::uint32_t j : query_radius(positions_[i], tol)) {
                if (j != i && !used[j]) {
                    used[j] = true;
                    rep[j] = i;
                }
            }
        }
        return rep;
    }

private:
    struct Cell {
        int x = 0;
        int y = 0;
        int z = 0;

        [[nodiscard]] bool operator==(const Cell& o) const noexcept {
            return x == o.x && y == o.y && z == o.z;
        }
    };

    struct CellHash {
        [[nodiscard]] std::size_t operator()(const Cell& c) const noexcept {
            // 三个小整数混合成 64 位再交给 std::hash。
            const std::uint64_t a = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) * 0x9e3779b97f4a7c15ULL;
            const std::uint64_t b = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.y)) * 0xc2b2ae3d27d4eb4fULL;
            const std::uint64_t d = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.z)) * 0x165667b19e3779f9ULL;
            return std::hash<std::uint64_t>{}(a ^ (b << 21) ^ (d << 42));
        }
    };

    [[nodiscard]] Cell cell_of(const Vec3& p) const noexcept {
        return {static_cast<int>(std::floor(p.x * inv_cell_)), static_cast<int>(std::floor(p.y * inv_cell_)),
                static_cast<int>(std::floor(p.z * inv_cell_))};
    }

    [[nodiscard]] static std::uint64_t key(const Cell& c) noexcept {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) << 42) |
               (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.y)) << 21) |
               static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.z));
    }

    double inv_cell_ = 1.0;
    std::vector<Vec3> positions_;
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> cells_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SPATIAL_HASH_HPP
