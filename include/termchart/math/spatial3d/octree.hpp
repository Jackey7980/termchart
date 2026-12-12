// octree.hpp —— 八叉树：点云/体素索引与半径查询（header-only）
//
// 与 kd 树的分工：kd 树按"中位数切一个轴"，适合查询分布稀疏的点云；
// 八叉树按"空间等分八格"，天然对齐体素网格、支持"取某层所有非空格"这类
// 操作（体渲染/占位图），代价是极端聚簇时会退化成链——用 `kMaxDepth` 兜底。
#ifndef TERMCHART_MATH_SPATIAL3D_OCTREE_HPP
#define TERMCHART_MATH_SPATIAL3D_OCTREE_HPP

#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

class Octree {
public:
    static constexpr std::uint32_t kLeafCapacity = 8;
    static constexpr int kMaxDepth = 10;
    static constexpr std::uint32_t kNone = 0xffffffffu;

    struct Cell {
        Vec3 center{};
        double half_extent = 0.0;
        int depth = 0;
        std::size_t count = 0;   // 该格内点数
        bool leaf = false;
    };

    void build(std::span<const Vec3> points) {
        points_.assign(points.begin(), points.end());
        index_.resize(points_.size());
        for (std::uint32_t i = 0; i < index_.size(); ++i) index_[i] = i;
        nodes_.clear();
        if (points_.empty()) return;
        Vec3 lo = points_[0];
        Vec3 hi = points_[0];
        for (const Vec3& p : points_) {
            lo = {std::fmin(lo.x, p.x), std::fmin(lo.y, p.y), std::fmin(lo.z, p.z)};
            hi = {std::fmax(hi.x, p.x), std::fmax(hi.y, p.y), std::fmax(hi.z, p.z)};
        }
        const Vec3 ext = hi - lo;
        const double half = 0.5 * std::fmax(1e-6, std::fmax(ext.x, std::fmax(ext.y, ext.z))) * 1.001;
        const Vec3 center = (lo + hi) * 0.5;
        build_node(center, half, 0, static_cast<std::uint32_t>(index_.size()), 0);
    }

    [[nodiscard]] bool empty() const noexcept { return points_.empty(); }
    [[nodiscard]] bool is_leaf(std::uint32_t node) const noexcept { return nodes_[node].leaf; }
    [[nodiscard]] std::uint32_t root() const noexcept { return nodes_.empty() ? kNone : 0; }
    [[nodiscard]] std::size_t node_count() const noexcept { return nodes_.size(); }

    // 半径查询：返回命中索引（不排序）。
    [[nodiscard]] std::vector<std::uint32_t> query_radius(const Vec3& q, double radius) const {
        std::vector<std::uint32_t> out;
        if (nodes_.empty() || !(radius > 0.0)) return out;
        const double r2 = radius * radius;
        radius_node(0, q, r2, out);
        return out;
    }

    // 某层的所有非空叶子格（体素化/占位图用）。
    [[nodiscard]] std::vector<Cell> cells_at_depth(int depth) const {
        std::vector<Cell> out;
        if (nodes_.empty() || depth < 0) return out;
        collect_cells(0, depth, out);
        return out;
    }

    // 统计最大深度与实际节点数（调试/自适应用）。
    [[nodiscard]] int max_depth() const noexcept {
        int d = 0;
        for (const Node& n : nodes_) d = n.depth > d ? n.depth : d;
        return d;
    }

private:
    struct Node {
        Vec3 center{};
        double half_extent = 0.0;
        std::uint32_t begin = 0;
        std::uint32_t end = 0;
        std::array<std::uint32_t, 8> child{kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone};
        int depth = 0;
        bool leaf = true;
    };

    void build_node(const Vec3& center, double half, std::uint32_t begin, std::uint32_t end, int depth) {
        const auto node_index = static_cast<std::uint32_t>(nodes_.size());
        Node n;
        n.center = center;
        n.half_extent = half;
        n.begin = begin;
        n.end = end;
        n.depth = depth;
        nodes_.push_back(n);
        if (end - begin <= kLeafCapacity || depth >= kMaxDepth) return;

        const double quarter = half * 0.5;
        std::array<std::vector<std::uint32_t>, 8> buckets;
        for (std::uint32_t i = begin; i < end; ++i) {
            const Vec3& p = points_[index_[i]];
            const std::size_t bit = static_cast<std::size_t>((p.x >= center.x ? 1 : 0) |
                                                             (p.y >= center.y ? 2 : 0) |
                                                             (p.z >= center.z ? 4 : 0));
            buckets[bit].push_back(index_[i]);
        }
        int non_empty = 0;
        for (const auto& b : buckets) non_empty += b.empty() ? 0 : 1;
        if (non_empty <= 1) return;  // 全部同格：再分无收益

        std::uint32_t cursor = begin;
        for (const auto& b : buckets) {
            for (std::uint32_t v : b) index_[cursor++] = v;
        }
        nodes_[node_index].leaf = false;
        cursor = begin;
        for (std::size_t bit = 0; bit < 8; ++bit) {
            const auto count = static_cast<std::uint32_t>(buckets[bit].size());
            if (count == 0) continue;
            const Vec3 child_center{center.x + ((bit & 1u) ? quarter : -quarter),
                                    center.y + ((bit & 2u) ? quarter : -quarter),
                                    center.z + ((bit & 4u) ? quarter : -quarter)};
            const auto child = static_cast<std::uint32_t>(nodes_.size());
            build_node(child_center, quarter, cursor, cursor + count, depth + 1);
            nodes_[node_index].child[bit] = child;
            cursor += count;
        }
    }

    void radius_node(std::uint32_t node_index, const Vec3& q, double r2,
                     std::vector<std::uint32_t>& out) const {
        const Node& node = nodes_[node_index];
        // 格心到查询点的最近距离 > 半径 + 外接球半径 → 整格剪掉。
        const Vec3 d = node.center - q;
        const double reach = std::sqrt(r2) + node.half_extent * 1.7320508075688772;  // √3
        if (d.dot(d) > reach * reach) return;
        if (node.leaf) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) {
                const std::uint32_t pi = index_[i];
                const Vec3 dv = points_[pi] - q;
                if (dv.dot(dv) <= r2) out.push_back(pi);
            }
            return;
        }
        for (std::uint32_t c : node.child) {
            if (c != kNone) radius_node(c, q, r2, out);
        }
    }

    void collect_cells(std::uint32_t node_index, int target, std::vector<Cell>& out) const {
        const Node& node = nodes_[node_index];
        if (node.leaf) {
            out.push_back(Cell{node.center, node.half_extent, node.depth, node.end - node.begin, true});
            return;
        }
        if (node.depth >= target) {
            out.push_back(Cell{node.center, node.half_extent, node.depth, node.end - node.begin, false});
            return;
        }
        for (std::uint32_t c : node.child) {
            if (c != kNone) collect_cells(c, target, out);
        }
    }

    std::vector<Vec3> points_;
    std::vector<std::uint32_t> index_;
    std::vector<Node> nodes_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_OCTREE_HPP
