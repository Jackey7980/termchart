// @concept C-09 —— 本文件落地：四趟单向求解、最大余数法、百分比与缓存（规格 1.17.1–1.17.10，header-only）
// solver.hpp —— 四趟单向求解、最大余数法、百分比与缓存（规格 1.17.1–1.17.10，header-only）
//
// 依赖图只有三条正向边：内容 → intrinsic → 尺寸 → 子件 box。没有反向边，所以
// 不需要"限轮数"，也不存在"偶尔要跑两次"。`measure` 只读自身 intrinsic 与约束，
// **不读子件**——一旦允许递归，整棵树就退化成 N 轮二次测量。
//
// 全程 1/64 格定点；余数向下传不丢；snap 只在 arrange 末尾发生一次。
#ifndef TERMCHART_LAYOUT_CORE_SOLVER_HPP
#define TERMCHART_LAYOUT_CORE_SOLVER_HPP

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <span>
#include <unordered_map>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/layout/core/box_model.hpp"
#include "termchart/layout/core/constraints.hpp"
#include "termchart/layout/core/core_axis.hpp"
#include "termchart/layout/core/intrinsic.hpp"
#include "termchart/layout/core/overflow.hpp"

namespace termchart::layout::core {

struct LayoutNode {
    Intrinsic intrinsic;
    BoxModel box;
    std::uint8_t containment = 0;
    OverflowMode overflow = OverflowMode::Clip;  // 每容器显式声明，不继承父
    bool bidirectional = false;                  // 本版不支持，显式报错
};

struct PlacedBox {
    SubRect box;             // 1/64 定点，布局权威
    termchart::Rect cells;   // 整格投影，整帧只 snap 一次（绘制用）
    std::uint32_t notes = 0;
};

struct LayoutFrameResult {
    Size size;
    std::vector<PlacedBox> children;
    std::uint32_t notes = 0;
    ErrorCode error = ErrorCode::Ok;
};

// 最大余数法：把 total（1/64 格定点整数）按权重分给 n 项，总和**精确**等于 total。
// 每层各自取整会得到 "3 个 1/3 → 0+0+0" 或 "1+1+1"，所以这里只做整数分配，
// 不 snap；嵌套时余数继续向下传。
inline void distribute_fixed(std::int32_t total, std::span<const std::uint32_t> weights,
                             std::span<std::int32_t> out) noexcept {
    assert(weights.size() == out.size());
    const std::size_t n = out.size();
    if (n == 0) {
        return;
    }
    const std::int64_t sum = std::accumulate(weights.begin(), weights.end(), std::int64_t{0});
    if (sum == 0) {
        // 全部等权：余数给前面的项，保证总和不变。
        const std::int32_t base = total / static_cast<std::int32_t>(n);
        const std::int32_t extra = total % static_cast<std::int32_t>(n);
        for (std::size_t i = 0; i < n; ++i) {
            out[i] = base + (static_cast<std::int32_t>(i) < extra ? 1 : 0);
        }
        return;
    }

    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::int64_t assigned = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::int64_t exact = static_cast<std::int64_t>(total) * weights[i];
        out[i] = static_cast<std::int32_t>(exact / sum);
        assigned += out[i];
    }
    // 余数按小数部分降序；同余数按 index 升序（稳定、可复现）。
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const std::int64_t ra = static_cast<std::int64_t>(total) * weights[a] % sum;
        const std::int64_t rb = static_cast<std::int64_t>(total) * weights[b] % sum;
        return ra > rb;
    });
    std::int32_t remaining = total - static_cast<std::int32_t>(assigned);
    for (std::size_t i = 0; remaining != 0 && i < order.size(); ++i) {
        const std::int32_t step = remaining > 0 ? 1 : -1;
        out[order[i]] += step;
        remaining -= step;
    }
}

// 百分比：基准是**父的 content box**，不是 padding box / border box。
// 基准断裂（父宽/高 auto）时退化为 auto 并记 note，不报错不崩。
[[nodiscard]] inline Extent resolve_percent(Extent percent, Extent content_basis,
                                            bool basis_known, std::uint32_t& notes) noexcept {
    if (!basis_known) {
        notes |= kNotePercentBasisBroken;
        return Extent{};
    }
    const std::int64_t value = static_cast<std::int64_t>(percent.fixed()) *
                               content_basis.fixed() / 64;
    return Extent::from_fixed(static_cast<std::int32_t>(value));
}

// 第 1 趟：measure —— 纯算术，只读自身 intrinsic + 自身 box model + 约束。
[[nodiscard]] inline Size measure_layout(const LayoutNode& node, Constraints constraints,
                                         std::uint32_t& notes) noexcept {
    notes |= constraints.normalize();
    const Extent prefer_w = node.intrinsic.max_content_w + node.box.outer_w(Extent{});
    const Extent prefer_h = node.intrinsic.max_content_h + node.box.outer_h(Extent{});
    if (prefer_w > constraints.max_w) {
        notes |= kNoteIntrinsicExceedsMax;  // 按 max 排，子件内部自行换行/截断
    }
    if (prefer_h > constraints.max_h) {
        notes |= kNoteIntrinsicExceedsMax;
    }
    return Size{constraints.clamp_w(prefer_w), constraints.clamp_h(prefer_h)};
}

// 第 2 趟：arrange —— 只做"给每个孩子一个确定的 box"，不回传高度。
inline std::vector<PlacedBox> arrange_layout(const SubRect& parent_content,
                                             std::span<const Intrinsic> children,
                                             const std::uint8_t containment) noexcept {
    const ContainPrune prune = contain_prune(containment);
    std::vector<PlacedBox> out;
    if (prune == ContainPrune::SkipArrange || prune == ContainPrune::SkipBoth) {
        return out;
    }
    out.reserve(children.size());
    std::vector<std::uint32_t> weights(children.size(), 0);
    for (std::size_t i = 0; i < children.size(); ++i) {
        weights[i] = static_cast<std::uint32_t>(std::max(0, children[i].max_content_w.fixed()));
    }
    std::vector<std::int32_t> widths(children.size(), 0);
    distribute_fixed(parent_content.w, std::span<const std::uint32_t>(weights),
                     std::span<std::int32_t>(widths));

    std::int32_t cursor = 0;
    for (std::size_t i = 0; i < children.size(); ++i) {
        const std::int32_t h = std::min(parent_content.h,
                                       std::max(0, children[i].max_content_h.fixed()));
        out.push_back(PlacedBox{SubRect{static_cast<std::int32_t>(parent_content.x + cursor),
                                        parent_content.y, widths[i], h}, {}, 0});
        cursor += widths[i];
    }
    return out;
}

// 一帧只 snap 一次：在 arrange 末尾把亚格框投影到覆盖格框。
// measure 阶段一律保留分数；与"绘制 snap / 命中不 snap"是三个不同的点。
[[nodiscard]] inline termchart::Rect snap_once(const SubRect& box) noexcept {
    return box.cells();
}

// intrinsic 缓存：键是 content_version；约束只进 measure 键，不进 intrinsic 键。
// 颜色 / 主题 / hover 不进键（它们不影响尺寸）。版本单调递增，不回收。
class LayoutCache {
public:
    struct IntrinsicKey {
        std::uint32_t node_id = 0;
        std::uint32_t content_version = 0;
        [[nodiscard]] bool operator==(const IntrinsicKey&) const noexcept = default;
    };
    struct IntrinsicKeyHash {
        [[nodiscard]] std::size_t operator()(const IntrinsicKey& k) const noexcept {
            return (static_cast<std::size_t>(k.node_id) << 32) | k.content_version;
        }
    };
    struct MeasureKey {
        std::uint32_t node_id = 0;
        std::uint32_t content_version = 0;
        std::uint64_t constraint_key = 0;
        [[nodiscard]] bool operator==(const MeasureKey&) const noexcept = default;
    };
    struct MeasureKeyHash {
        [[nodiscard]] std::size_t operator()(const MeasureKey& k) const noexcept {
            return static_cast<std::size_t>(k.node_id ^ (k.content_version << 1) ^
                                            (k.constraint_key << 2));
        }
    };

    [[nodiscard]] const Intrinsic* find_intrinsic(std::uint32_t node_id,
                                                  std::uint32_t version) const noexcept {
        const auto it = intrinsics_.find(IntrinsicKey{node_id, version});
        return it == intrinsics_.end() ? nullptr : &it->second;
    }
    void remember_intrinsic(std::uint32_t node_id, const Intrinsic& value) {
        intrinsics_[{node_id, value.content_version}] = value;
    }

    // 一帧内同一节点 measure 两次 = 缓存失效条件写错了，直接断言（实现 bug）。
    [[nodiscard]] Size measure(std::uint32_t node_id, const LayoutNode& node,
                               Constraints constraints, std::uint32_t frame,
                               std::uint32_t& notes) noexcept {
        const MeasureKey key{node_id, node.intrinsic.content_version,
                             constraints_key(constraints)};
        const auto it = measures_.find(key);
        if (it != measures_.end()) {
            assert(it->second.frame != frame &&
                   "同一节点一帧内 measure 被调用 > 1 次：缓存失效条件写错");
            return it->second.size;
        }
        const Size size = measure_layout(node, constraints, notes);
        measures_[key] = CachedMeasure{frame, size};
        return size;
    }

    [[nodiscard]] std::size_t intrinsic_entries() const noexcept { return intrinsics_.size(); }
    [[nodiscard]] std::size_t measure_entries() const noexcept { return measures_.size(); }
    void clear() noexcept { intrinsics_.clear(); measures_.clear(); }

private:
    struct CachedMeasure {
        std::uint32_t frame = 0;
        Size size;
    };
    std::unordered_map<IntrinsicKey, Intrinsic, IntrinsicKeyHash> intrinsics_;
    std::unordered_map<MeasureKey, CachedMeasure, MeasureKeyHash> measures_;
};

// 四趟求解的入口。第 0 趟由调用方自下而上算好 intrinsic（可缓存），这里从第 1 趟开始。
// 第 3 趟 build 的产物就是 PlacedBox 列表（渲染侧据此产 Node），不再另建一套 IR。
[[nodiscard]] inline LayoutFrameResult layout_frame(const LayoutNode& node,
                                                    std::span<const Intrinsic> children,
                                                    Constraints constraints,
                                                    LayoutCache& cache, std::uint32_t node_id,
                                                    std::uint32_t frame,
                                                    std::uint8_t containment) noexcept {
    LayoutFrameResult out;
    if (node.bidirectional) {
        out.error = ErrorCode::NotImplemented;  // 1.17.5 证明它是伪需求；真需要时只允许一层
        return out;
    }
    out.notes |= constraints.normalize();

    // 1. measure：不读子件，只查缓存 + 纯算术。
    out.size = cache.measure(node_id, node, constraints, frame, out.notes);

    // 2. arrange：把确定的 content box 分给子件；contain 在这里剪枝。
    const SubRect outer{0, 0, out.size.w.fixed(), out.size.h.fixed()};
    const SubRect content = content_box(outer, node.box);
    out.children = arrange_layout(content, children, containment);

    // 3. build：每个子框 snap 一次（整帧唯一 snap 点），产给渲染侧的最终几何。
    for (PlacedBox& placed : out.children) {
        placed.cells = snap_once(placed.box);
    }
    return out;
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_SOLVER_HPP
