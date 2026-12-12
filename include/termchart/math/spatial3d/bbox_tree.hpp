// bbox_tree.hpp —— 静态 BVH：批量视锥剔除与射线查询（header-only）
//
// 构建用**最长轴中位数分裂**而不是 SAH：SAH 每次要对候选划分做面积代价评估，
// 构建慢一个量级、查询快 10~20%；终端图表的图元量（万级）里构建时间更显眼，
// 因此选 median。文件头写清取舍，避免以后有人误以为这是 SAH 实现。
//
// 遍历顺序：视锥剔除与射线都用"先近后远"的顺序，射线查询可以在首个命中后
// 提前返回（`first_hit_only`）。
#ifndef TERMCHART_MATH_SPATIAL3D_BBOX_TREE_HPP
#define TERMCHART_MATH_SPATIAL3D_BBOX_TREE_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/spatial3d/frustum.hpp"
#include "termchart/math/spatial3d/intersect3.hpp"

namespace termchart::math::spatial3d {

// 每个图元用一个包围盒描述（中心 + 半长），BVH 只处理"盒子"。
struct BvhItem {
    Vec3 center{};
    Vec3 half_extents{};
    std::uint32_t id = 0;  // 调用方的图元索引
};

class BboxTree {
public:
    static constexpr std::uint32_t kLeafCapacity = 4;
    static constexpr std::uint32_t kNone = 0xffffffffu;

    struct Hit {
        std::uint32_t id = 0;
        double t = 0.0;
    };

    void build(std::span<const BvhItem> items) {
        items_.assign(items.begin(), items.end());
        order_.resize(items_.size());
        for (std::uint32_t i = 0; i < order_.size(); ++i) order_[i] = i;
        nodes_.clear();
        if (!order_.empty()) build_node(0, static_cast<std::uint32_t>(order_.size()));
    }

    [[nodiscard]] bool empty() const noexcept { return items_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return items_.size(); }
    [[nodiscard]] std::size_t node_count() const noexcept { return nodes_.size(); }

    // 批量视锥剔除：返回可见图元 id。宁可多返回也不漏（保守）。
    [[nodiscard]] std::vector<std::uint32_t> cull(const Frustum& frustum) const {
        std::vector<std::uint32_t> out;
        if (nodes_.empty()) return out;
        cull_node(0, frustum, out);
        return out;
    }

    // 射线查询：返回全部命中图元（按 t 升序）；first_hit_only 时只返回最近一个。
    [[nodiscard]] std::vector<Hit> raycast(const Vec3& origin, const Vec3& dir,
                                           bool first_hit_only = false) const {
        std::vector<Hit> out;
        if (nodes_.empty()) return out;
        ray_node(0, origin, dir, first_hit_only, out);
        std::sort(out.begin(), out.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
        if (first_hit_only && out.size() > 1) out.resize(1);
        return out;
    }

private:
    struct Node {
        Vec3 center{};
        Vec3 half_extents{};
        std::uint32_t begin = 0;
        std::uint32_t end = 0;
        std::uint32_t left = kNone;
        std::uint32_t right = kNone;
        bool leaf = true;
    };

    void build_node(std::uint32_t begin, std::uint32_t end) {
        const auto node_index = static_cast<std::uint32_t>(nodes_.size());
        nodes_.push_back(Node{});
        Vec3 lo{1e300, 1e300, 1e300};
        Vec3 hi{-1e300, -1e300, -1e300};
        for (std::uint32_t i = begin; i < end; ++i) {
            const BvhItem& it = items_[order_[i]];
            lo = {std::fmin(lo.x, it.center.x - it.half_extents.x), std::fmin(lo.y, it.center.y - it.half_extents.y),
                  std::fmin(lo.z, it.center.z - it.half_extents.z)};
            hi = {std::fmax(hi.x, it.center.x + it.half_extents.x), std::fmax(hi.y, it.center.y + it.half_extents.y),
                  std::fmax(hi.z, it.center.z + it.half_extents.z)};
        }
        nodes_[node_index].begin = begin;
        nodes_[node_index].end = end;
        nodes_[node_index].center = (lo + hi) * 0.5;
        nodes_[node_index].half_extents = (hi - lo) * 0.5;
        if (end - begin <= kLeafCapacity) return;

        const Vec3 ext = hi - lo;
        const int axis = ext.x >= ext.y && ext.x >= ext.z ? 0 : (ext.y >= ext.z ? 1 : 2);
        const std::uint32_t mid = begin + (end - begin) / 2;
        std::nth_element(order_.begin() + begin, order_.begin() + mid, order_.begin() + end,
                         [this, axis](std::uint32_t a, std::uint32_t b) {
                             return items_[a].center[static_cast<std::size_t>(axis)] <
                                    items_[b].center[static_cast<std::size_t>(axis)];
                         });
        nodes_[node_index].leaf = false;
        const auto left = static_cast<std::uint32_t>(nodes_.size());
        build_node(begin, mid);
        const auto right = static_cast<std::uint32_t>(nodes_.size());
        build_node(mid, end);
        nodes_[node_index].left = left;
        nodes_[node_index].right = right;
    }

    void cull_node(std::uint32_t node_index, const Frustum& frustum, std::vector<std::uint32_t>& out) const {
        const Node& node = nodes_[node_index];
        if (!frustum.visible_box(node.center, node.half_extents)) return;
        if (node.leaf) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) out.push_back(items_[order_[i]].id);
            return;
        }
        if (node.left != kNone) cull_node(node.left, frustum, out);
        if (node.right != kNone) cull_node(node.right, frustum, out);
    }

    void ray_node(std::uint32_t node_index, const Vec3& origin, const Vec3& dir, bool first_hit_only,
                  std::vector<Hit>& out) const {
        const Node& node = nodes_[node_index];
        if (!ray_box(origin, dir, node.center, node.half_extents)) return;
        if (node.leaf) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) {
                const BvhItem& it = items_[order_[i]];
                const ::termchart::math::spatial3d::Hit h = ray_box(origin, dir, it.center, it.half_extents);
                if (h.hit) out.push_back(Hit{it.id, h.t});
            }
            return;
        }
        // 先近后远：两子节点的入口参数小者优先，提前返回时才是真最近。
        const double tl = entry_t(node.left, origin, dir);
        const double tr = entry_t(node.right, origin, dir);
        const bool left_first = tl <= tr;
        const std::uint32_t a = left_first ? node.left : node.right;
        const std::uint32_t b = left_first ? node.right : node.left;
        if (a != kNone) ray_node(a, origin, dir, first_hit_only, out);
        if (first_hit_only && !out.empty()) return;
        if (b != kNone) ray_node(b, origin, dir, first_hit_only, out);
    }

    [[nodiscard]] double entry_t(std::uint32_t node_index, const Vec3& origin, const Vec3& dir) const {
        if (node_index == kNone) return 1e300;
        const Node& node = nodes_[node_index];
        const ::termchart::math::spatial3d::Hit h = ray_box(origin, dir, node.center, node.half_extents);
        return h.hit ? h.t : 1e300;
    }

    std::vector<BvhItem> items_;
    std::vector<std::uint32_t> order_;
    std::vector<Node> nodes_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_BBOX_TREE_HPP
