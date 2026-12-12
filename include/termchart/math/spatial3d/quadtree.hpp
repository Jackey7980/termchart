// quadtree.hpp —— 二维四叉树：点聚合与矩形查询（header-only）
//
// 与 chart 层的聚合桶不同：这里只吃"二维点 + 权重"，输出"哪些点落在矩形里、
// 某区域的总权重/极值"，不涉及任何图表语义（热力图/等值线加速都复用它）。
#ifndef TERMCHART_MATH_SPATIAL3D_QUADTREE_HPP
#define TERMCHART_MATH_SPATIAL3D_QUADTREE_HPP

#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace termchart::math::spatial3d {

struct Point2 {
    double x = 0.0;
    double y = 0.0;
};

struct Rect2 {
    double min_x = 0.0;
    double min_y = 0.0;
    double max_x = 0.0;
    double max_y = 0.0;

    [[nodiscard]] bool contains(const Point2& p) const noexcept {
        return p.x >= min_x && p.x <= max_x && p.y >= min_y && p.y <= max_y;
    }

    [[nodiscard]] bool overlaps(const Rect2& o) const noexcept {
        return !(o.min_x > max_x || o.max_x < min_x || o.min_y > max_y || o.max_y < min_y);
    }

    [[nodiscard]] Rect2 quadrant(int q) const noexcept {
        const double mx = (min_x + max_x) * 0.5;
        const double my = (min_y + max_y) * 0.5;
        if (q == 0) return {min_x, min_y, mx, my};
        if (q == 1) return {mx, min_y, max_x, my};
        if (q == 2) return {min_x, my, mx, max_y};
        return {mx, my, max_x, max_y};
    }
};

class QuadTree {
public:
    static constexpr std::uint32_t kLeafCapacity = 8;
    static constexpr int kMaxDepth = 12;
    static constexpr std::uint32_t kNone = 0xffffffffu;

    struct Aggregate {
        std::size_t count = 0;
        double sum_weight = 0.0;
        double min_weight = 0.0;
        double max_weight = 0.0;
    };

    // weights 为空或长度不符时全部按 1.0。
    void build(std::span<const Point2> points, std::span<const double> weights = {}) {
        points_.assign(points.begin(), points.end());
        weights_.assign(points_.size(), 1.0);
        if (weights.size() == points_.size()) weights_.assign(weights.begin(), weights.end());
        index_.resize(points_.size());
        for (std::uint32_t i = 0; i < index_.size(); ++i) index_[i] = i;
        nodes_.clear();
        if (points_.empty()) return;
        Rect2 b{points_[0].x, points_[0].y, points_[0].x, points_[0].y};
        for (const Point2& p : points_) {
            b.min_x = std::fmin(b.min_x, p.x);
            b.min_y = std::fmin(b.min_y, p.y);
            b.max_x = std::fmax(b.max_x, p.x);
            b.max_y = std::fmax(b.max_y, p.y);
        }
        // 零面积给余量，否则象限中点与点重合、永不细分。
        if (b.max_x - b.min_x < 1e-12) b.max_x = b.min_x + 1.0;
        if (b.max_y - b.min_y < 1e-12) b.max_y = b.min_y + 1.0;
        build_node(b, 0, static_cast<std::uint32_t>(index_.size()), 0);
    }

    [[nodiscard]] bool empty() const noexcept { return points_.empty(); }
    [[nodiscard]] const std::vector<Point2>& points() const noexcept { return points_; }

    void query(const Rect2& rect, std::vector<std::uint32_t>& out) const {
        if (!nodes_.empty()) query_node(0, rect, out);
    }

    [[nodiscard]] Aggregate aggregate(const Rect2& rect) const {
        Aggregate agg;
        std::vector<std::uint32_t> hits;
        query(rect, hits);
        bool first = true;
        for (std::uint32_t idx : hits) {
            const double w = weights_[idx];
            agg.sum_weight += w;
            agg.min_weight = first ? w : std::fmin(agg.min_weight, w);
            agg.max_weight = first ? w : std::fmax(agg.max_weight, w);
            first = false;
        }
        agg.count = hits.size();
        return agg;
    }

private:
    struct Node {
        Rect2 bounds{};
        std::uint32_t begin = 0;
        std::uint32_t end = 0;
        std::array<std::uint32_t, 4> child{kNone, kNone, kNone, kNone};
    };

    void build_node(const Rect2& bounds, std::uint32_t begin, std::uint32_t end, int depth) {
        const auto node_index = static_cast<std::uint32_t>(nodes_.size());
        nodes_.push_back(Node{bounds, begin, end, {kNone, kNone, kNone, kNone}});
        if (end - begin <= kLeafCapacity || depth >= kMaxDepth) return;

        std::array<std::vector<std::uint32_t>, 4> buckets;
        for (std::uint32_t i = begin; i < end; ++i) {
            const Point2& p = points_[index_[i]];
            const std::size_t q = static_cast<std::size_t>((p.x >= (bounds.min_x + bounds.max_x) * 0.5 ? 1 : 0) +
                                                           (p.y >= (bounds.min_y + bounds.max_y) * 0.5 ? 2 : 0));
            buckets[q].push_back(index_[i]);
        }
        int non_empty = 0;
        for (const auto& b : buckets) non_empty += b.empty() ? 0 : 1;
        if (non_empty <= 1) return;  // 全挤在一个象限：再分无收益

        std::uint32_t cursor = begin;
        for (const auto& b : buckets) {
            for (std::uint32_t v : b) index_[cursor++] = v;
        }
        cursor = begin;
        for (std::size_t q = 0; q < 4; ++q) {
            const auto count = static_cast<std::uint32_t>(buckets[q].size());
            if (count == 0) continue;
            const auto child = static_cast<std::uint32_t>(nodes_.size());
            build_node(bounds.quadrant(static_cast<int>(q)), cursor, cursor + count, depth + 1);
            nodes_[node_index].child[q] = child;
            cursor += count;
        }
    }

    void query_node(std::uint32_t node_index, const Rect2& rect, std::vector<std::uint32_t>& out) const {
        const Node& node = nodes_[node_index];
        if (!node.bounds.overlaps(rect)) return;
        bool is_leaf = true;
        for (std::uint32_t c : node.child) is_leaf = is_leaf && c == kNone;
        if (is_leaf) {
            for (std::uint32_t i = node.begin; i < node.end; ++i) {
                const std::uint32_t pi = index_[i];
                if (rect.contains(points_[pi])) out.push_back(pi);
            }
            return;
        }
        for (std::uint32_t c : node.child) {
            if (c != kNone) query_node(c, rect, out);
        }
    }

    std::vector<Point2> points_;
    std::vector<double> weights_;
    std::vector<std::uint32_t> index_;
    std::vector<Node> nodes_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_QUADTREE_HPP
