// atlas.hpp —— 贴图图集打包（header-only）
//
// 输入一组矩形尺寸，输出它们在有限宽度图集里的位置。两种算法：
//   * pack_shelf：按高度降序逐行排（shelf / 层架）。快、可预测，适合尺寸相近的精灵；
//   * pack_skyline：维护"天际线"折线段，每次找让新矩形顶边最低的位置。
//     尺寸差异大时比 shelf 省面积，代价是 O(n·段数)。
//
// 输出仍是标量/整数几何（图集尺寸 + 矩形列表 + UV 范围），不碰像素。
// 打包失败（单块超过 max_width/height）时该块的 valid = false，其余照常排 ——
// 不静默把它塞进画布，让调用方自己决定跳过还是报错。
#ifndef TERMCHART_MATH_SPATIAL3D_ATLAS_HPP
#define TERMCHART_MATH_SPATIAL3D_ATLAS_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

namespace termchart::math::spatial3d {

struct AtlasRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool valid = false;
};

struct AtlasLayout {
    int width = 0;    // 实际使用宽度（≤ max_width）
    int height = 0;   // 实际使用高度
    std::vector<AtlasRect> rects;  // 与输入同序
    double occupancy = 0.0;        // 已用面积 / (width*height)

    [[nodiscard]] bool all_placed() const noexcept {
        for (const AtlasRect& r : rects) {
            if (!r.valid) return false;
        }
        return true;
    }
};

// 图集矩形 → 归一化 UV 范围 {u0, v0, u1, v1}（v 轴向上：v0 为底部）。
[[nodiscard]] inline std::array<double, 4> uv_rect(const AtlasRect& rect, int atlas_width,
                                                   int atlas_height) {
    if (atlas_width <= 0 || atlas_height <= 0 || !rect.valid) return {0.0, 0.0, 0.0, 0.0};
    const double w = static_cast<double>(atlas_width);
    const double h = static_cast<double>(atlas_height);
    return {static_cast<double>(rect.x) / w,
            1.0 - static_cast<double>(rect.y + rect.height) / h,
            static_cast<double>(rect.x + rect.width) / w,
            1.0 - static_cast<double>(rect.y) / h};
}

namespace detail {

inline void finish_layout(AtlasLayout& layout, const std::vector<std::array<int, 2>>& sizes) {
    int used_w = 0;
    int used_h = 0;
    double area = 0.0;
    for (const AtlasRect& r : layout.rects) {
        if (!r.valid) continue;
        used_w = std::max(used_w, r.x + r.width);
        used_h = std::max(used_h, r.y + r.height);
        area += static_cast<double>(r.width) * static_cast<double>(r.height);
    }
    layout.width = used_w;
    layout.height = used_h;
    const double total = static_cast<double>(used_w) * static_cast<double>(used_h);
    layout.occupancy = total > 0.0 ? area / total : 0.0;
    (void)sizes;
}

}  // namespace detail

// 层架打包。padding 同时加到矩形右边与下边（用 0 表示紧密贴）。
inline AtlasLayout pack_shelf(const std::vector<std::array<int, 2>>& sizes, int max_width,
                              int padding = 0) {
    AtlasLayout layout;
    layout.rects.assign(sizes.size(), AtlasRect{});
    if (sizes.empty() || max_width <= 0) return layout;

    std::vector<std::size_t> order(sizes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&sizes](std::size_t a, std::size_t b) {
        if (sizes[a][1] != sizes[b][1]) return sizes[a][1] > sizes[b][1];  // 高者先
        return sizes[a][0] > sizes[b][0];
    });

    int cursor_x = 0;
    int cursor_y = 0;
    int shelf_height = 0;
    for (std::size_t idx : order) {
        const int w = std::max(0, sizes[idx][0]);
        const int h = std::max(0, sizes[idx][1]);
        if (w <= 0 || h <= 0 || w > max_width) continue;
        if (cursor_x + w > max_width && cursor_x > 0) {
            cursor_y += shelf_height + padding;
            cursor_x = 0;
            shelf_height = 0;
        }
        AtlasRect& r = layout.rects[idx];
        r.x = cursor_x;
        r.y = cursor_y;
        r.width = w;
        r.height = h;
        r.valid = true;
        cursor_x += w + padding;
        shelf_height = std::max(shelf_height, h);
    }
    detail::finish_layout(layout, sizes);
    return layout;
}

// 天际线打包。max_height 只用于"放不下就放弃该块"的判定，不预分配。
inline AtlasLayout pack_skyline(const std::vector<std::array<int, 2>>& sizes, int max_width,
                                int max_height = 1 << 20, int padding = 0) {
    AtlasLayout layout;
    layout.rects.assign(sizes.size(), AtlasRect{});
    if (sizes.empty() || max_width <= 0) return layout;

    // 天际线段：每段 [x, x+width) 的高度 y。
    struct Segment {
        int x;
        int width;
        int y;
    };
    std::vector<Segment> skyline{{0, max_width, 0}};

    std::vector<std::size_t> order(sizes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&sizes](std::size_t a, std::size_t b) {
        const long long area_a = static_cast<long long>(sizes[a][0]) * sizes[a][1];
        const long long area_b = static_cast<long long>(sizes[b][0]) * sizes[b][1];
        if (area_a != area_b) return area_a > area_b;  // 大块先放，天际线更平
        return sizes[a][1] > sizes[b][1];
    });

    for (std::size_t idx : order) {
        const int w = std::max(0, sizes[idx][0]);
        const int h = std::max(0, sizes[idx][1]);
        if (w <= 0 || h <= 0 || w > max_width) continue;

        int best_x = -1;
        int best_y = 0;
        int best_waste = 0;
        int best_top = 0;
        for (std::size_t i = 0; i < skyline.size(); ++i) {
            // 从该段起点向右尝试放下宽度 w。
            if (skyline[i].x + w > max_width) continue;
            int y = 0;
            int remaining = w;
            std::size_t j = i;
            while (remaining > 0 && j < skyline.size()) {
                y = std::max(y, skyline[j].y);
                remaining -= skyline[j].width;
                ++j;
            }
            if (remaining > 0) continue;
            const int top = y + h;
            if (top > max_height) continue;
            const int waste = top - skyline[i].y;
            if (best_x < 0 || top < best_top || (top == best_top && waste < best_waste)) {
                best_x = skyline[i].x;
                best_y = y;
                best_top = top;
                best_waste = waste;
            }
        }
        if (best_x < 0) continue;

        AtlasRect& r = layout.rects[idx];
        r.x = best_x;
        r.y = best_y;
        r.width = w;
        r.height = h;
        r.valid = true;

        // 更新天际线：把 [best_x, best_x+w) 抬到 best_y+h，再与相邻同高段合并。
        const int raised = best_y + h + padding;
        std::vector<Segment> next;
        next.reserve(skyline.size() + 2);
        const int end_x = std::min(max_width, best_x + w + padding);
        for (const Segment& seg : skyline) {
            const int seg_end = seg.x + seg.width;
            if (seg_end <= best_x || seg.x >= end_x) {
                next.push_back(seg);
                continue;
            }
            if (seg.x < best_x) next.push_back(Segment{seg.x, best_x - seg.x, seg.y});
            if (seg_end > end_x) next.push_back(Segment{end_x, seg_end - end_x, seg.y});
        }
        next.push_back(Segment{best_x, end_x - best_x, raised});
        std::sort(next.begin(), next.end(),
                  [](const Segment& a, const Segment& b) { return a.x < b.x; });
        // 合并同高相邻段。
        std::vector<Segment> merged;
        merged.reserve(next.size());
        for (const Segment& seg : next) {
            if (seg.width <= 0) continue;
            if (!merged.empty() && merged.back().y == seg.y &&
                merged.back().x + merged.back().width == seg.x) {
                merged.back().width += seg.width;
            } else {
                merged.push_back(seg);
            }
        }
        skyline = std::move(merged);
    }
    detail::finish_layout(layout, sizes);
    return layout;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_ATLAS_HPP
