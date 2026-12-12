// label.hpp —— 3D 标签避让：按屏幕格位分桶，按深度优先保留近处标签
//
// 2D 的 label_avoid 直接套投影后的 3D 标签会「避让后指向错误的点」，故自带一份。
#ifndef TERMCHART_CHART_SPATIAL3D_LABEL_HPP
#define TERMCHART_CHART_SPATIAL3D_LABEL_HPP

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Label3 {
    Projected at{};
    std::string text{};
};

// 同一格位只保留深度最小者；其余向下一行错位（最多 3 行），仍冲突则丢弃并记 notes。
inline void draw_labels(RasterTarget& target, std::vector<Label3> labels) {
    std::stable_sort(labels.begin(), labels.end(), [](const Label3& a, const Label3& b) {
        return a.at.depth < b.at.depth;
    });
    std::vector<std::pair<std::int64_t, std::int64_t>> used;
    std::size_t dropped = 0;
    for (const Label3& label : labels) {
        if (!label.at.visible || label.text.empty()) continue;
        const std::int64_t gx = ZBuffer::fixed(label.at.x) / 65536;
        std::int64_t gy = ZBuffer::fixed(label.at.y) / 65536;
        int shift = 0;
        while (shift < 3 &&
               std::find(used.begin(), used.end(), std::make_pair(gx, gy + shift)) != used.end()) {
            ++shift;
        }
        if (shift == 3) {
            ++dropped;
            continue;
        }
        used.emplace_back(gx, gy + shift);
        target.overlay_text(static_cast<double>(gx), static_cast<double>(gy + shift), label.text,
                            shade(label.at.depth));
    }
    if (dropped > 0) target.note("labels_dropped", std::to_string(dropped));
}

}  // namespace termchart::chart::spatial3d

#endif
