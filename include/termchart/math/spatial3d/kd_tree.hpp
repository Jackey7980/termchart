// kd_tree.hpp —— 静态 kd 树：kNN 与半径查询（header-only）
//
// 构建：按最大值轴中位数切分（`nth_element`，O(n log n)），只存索引不搬点。
// 查询：kNN 用"上界优先队列 + 分裂平面剪枝"——当 PQ 里已有 k 个且
// `|q[axis] - split|` 超过当前最差距离时整枝跳过，这是 kd 树唯一的剪枝依据。
//
// 树是静态的（构建后不改）：动态插入会让剪枝失效，那种场景用 `spatial_hash.hpp`。
#ifndef TERMCHART_MATH_SPATIAL3D_KD_TREE_HPP
#define TERMCHART_MATH_SPATIAL3D_KD_TREE_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

class KdTree {
public:
    struct Node {
        std::uint32_t begin = 0;   // 指向 order_ 的区间 [begin, end)
        std::uint32_t end = 0;
        std::uint32_t left = kNone;
        std::uint32_t right = kNone;
        int axis = 0;
        double split = 0.0;
    };

    struct Neighbor {
        std::uint32_t index = 0;
        double distance_squared = 0.0;
    };

    static constexpr std::uint32_t kNone = 0xffffffffu;
    static constexpr std::uint32_t kLeafSize = 8;

    void build(std::span<const Vec3> points) {
        points_.assign(points.begin(), points.end());
        order_.resize(points_.size());
        for (std::uint32_t i = 0; i < order_.size(); ++i) order_[i] = i;
        nodes_.clear();
        if (!order_.empty()) build_node(0, static_cast<std::uint32_t>(order_.size()));
    }

    [[nodiscard]] bool empty() const noexcept { return points_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return points_.size(); }
    [[nodiscard]] const std::vector<Vec3>& points() const noexcept { return points_; }

    // 半径查询（闭区间）：返回索引 + 距离平方，按距离升序。
    [[nodiscard]] std::vector<Neighbor> query_radius(const Vec3& q, double radius) const {
        std::vector<Neighbor> out;
        if (radius <= 0.0 || nodes_.empty()) return out;
        const double r2 = radius * radius;
        radius_search(0, q, r2, out);
        std::sort(out.begin(), out.end(),
                  [](const Neighbor& a, const Neighbor& b) { return a.distance_squared < b.distance_squared; });
        return out;
    }

    // kNN：返回至多 k 个，按距离升序。k=0 或空树返回空。
    [[nodiscard]] std::vector<Neighbor> query_knn(const Vec3& q, std::size_t k) const {
        std::vector<Neighbor> out;
        if (k == 0 || nodes_.empty()) return out;
        knn_search(0, q, k, out);
        std::sort(out.begin(), out.end(),
                  [](const Neighbor& a, const Neighbor& b) { return a.distance_squared < b.distance_squared; });
        return out;
    }

private:
    void build_node(std::uint32_t begin, std::uint32_t end) {
        const auto node_index = static_cast<std::uint32_t>(nodes_.size());
        nodes_.push_back({});
        Node& node = nodes_.back();
        node.begin = begin;
        node.end = end;
        if (end - begin <= kLeafSize) return;

        // 按包围盒最长轴切；退化（共面/共线）时仍能切，只是轴固定为 0/1/2。
        Vec3 lo = points_[order_[begin]];
        Vec3 hi = lo;
        for (std::uint32_t i = begin + 1; i < end; ++i) {
            const Vec3& p = points_[order_[i]];
            lo = {std::fmin(lo.x, p.x), std::fmin(lo.y, p.y), std::fmin(lo.z, p.z)};
            hi = {std::fmax(hi.x, p.x), std::fmax(hi.y, p.y), std::fmax(hi.z, p.z)};
        }
        const Vec3 ext = hi - lo;
        node.axis = ext.x >= ext.y && ext.x >= ext.z ? 0 : (ext.y >= ext.z ? 1 : 2);

        const std::uint32_t mid = begin + (end - begin) / 2;
        const int axis = node.axis;
        std::nth_element(order_.begin() + begin, order_.begin() + mid, order_.begin() + end,
                         [this, axis](std::uint32_t a, std::uint32_t b) {
                             return points_[a][static_cast<std::size_t>(axis)] <
                                    points_[b][static_cast<std::size_t>(axis)];
                         });
        node.split = points_[order_[mid]][static_cast<std::size_t>(axis)];

        // nth_element 之后 nodes_ 可能已扩容，必须重新取引用。
        nodes_[node_index].left = build_child(begin, mid);
        nodes_[node_index].right = build_child(mid, end);
    }

    [[nodiscard]] std::uint32_t build_child(std::uint32_t begin, std::uint32_t end) {
        if (begin >= end) return kNone;
        const auto idx = static_cast<std::uint32_t>(nodes_.size());
        build_node(begin, end);
        return idx;
    }

    void radius_search(std::uint32_t node_index, const Vec3& q, double r2,
                       std::vector<Neighbor>& out) const {
        const Node& node = nodes_[node_index];
        if (node.left == kNone && node.right == kNone) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) {
                const std::uint32_t pi = order_[i];
                const Vec3 d = points_[pi] - q;
                const double d2 = d.dot(d);
                if (d2 <= r2) out.push_back({pi, d2});
            }
            return;
        }
        const double delta = q[static_cast<std::size_t>(node.axis)] - node.split;
        if (delta <= 0.0) {
            if (node.left != kNone) radius_search(node.left, q, r2, out);
            if (delta * delta <= r2 && node.right != kNone) radius_search(node.right, q, r2, out);
        } else {
            if (node.right != kNone) radius_search(node.right, q, r2, out);
            if (delta * delta <= r2 && node.left != kNone) radius_search(node.left, q, r2, out);
        }
    }

    // 递归收集后由调用方排序；上界用"当前第 k 差的距离"剪枝，所以必须维护堆性质。
    void knn_search(std::uint32_t node_index, const Vec3& q, std::size_t k,
                    std::vector<Neighbor>& out) const {
        const Node& node = nodes_[node_index];
        if (node.left == kNone && node.right == kNone) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) {
                const std::uint32_t pi = order_[i];
                const Vec3 d = points_[pi] - q;
                push_candidate(out, {pi, d.dot(d)}, k);
            }
            return;
        }
        const double delta = q[static_cast<std::size_t>(node.axis)] - node.split;
        const std::uint32_t near_child = delta <= 0.0 ? node.left : node.right;
        const std::uint32_t far_child = delta <= 0.0 ? node.right : node.left;
        if (near_child != kNone) knn_search(near_child, q, k, out);
        const double worst = out.size() < k ? std::numeric_limits<double>::infinity() : out.back().distance_squared;
        if (delta * delta < worst && far_child != kNone) knn_search(far_child, q, k, out);
    }

    static void push_candidate(std::vector<Neighbor>& out, Neighbor cand, std::size_t k) {
        if (out.size() < k) {
            out.push_back(cand);
            std::sort(out.begin(), out.end(),
                      [](const Neighbor& a, const Neighbor& b) { return a.distance_squared < b.distance_squared; });
            return;
        }
        if (cand.distance_squared >= out.back().distance_squared) return;
        out.back() = cand;
        std::sort(out.begin(), out.end(),
                  [](const Neighbor& a, const Neighbor& b) { return a.distance_squared < b.distance_squared; });
    }

    std::vector<Vec3> points_;
    std::vector<std::uint32_t> order_;
    std::vector<Node> nodes_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_KD_TREE_HPP
