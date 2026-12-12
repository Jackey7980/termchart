// zbuffer4.hpp —— 4D 分层深度缓冲：按 w 分桶，桶内做 z 测试
//
// 复用 spatial3d::zbuffer（2×4 子像素 + 16 位深度键）；w 只是桶号，
// 桶内深度仍用 Projected.depth（0 近 1 远）。
#ifndef TERMCHART_CHART_SPATIAL4D_ZBUFFER4_HPP
#define TERMCHART_CHART_SPATIAL4D_ZBUFFER4_HPP

#include <algorithm>
#include <cstddef>
#include <vector>

#include "termchart/chart/spatial3d/zbuffer.hpp"
#include "termchart/chart/spatial4d/depth.hpp"

namespace termchart::chart::spatial4d {

class ZBuffer4 {
public:
    ZBuffer4(std::size_t cols, std::size_t rows, std::size_t buckets = 8)
        : cols_(cols), rows_(rows), buckets_(std::max<std::size_t>(1, buckets)) {
        layers_.reserve(buckets_);
        for (std::size_t i = 0; i < buckets_; ++i) layers_.emplace_back(cols, rows);
    }

    [[nodiscard]] std::size_t bucket_of(double w, double wmin, double wmax) const noexcept {
        if (!(wmax > wmin)) return 0;
        const double t = util::clamp<double>((w - wmin) / (wmax - wmin), 0.0, 1.0);
        return std::min(buckets_ - 1, static_cast<std::size_t>(t * static_cast<double>(buckets_ - 1)));
    }

    [[nodiscard]] spatial3d::ZBuffer& layer(std::size_t index) noexcept { return layers_[index]; }
    [[nodiscard]] const spatial3d::ZBuffer& layer(std::size_t index) const noexcept {
        return layers_[index];
    }
    [[nodiscard]] std::size_t buckets() const noexcept { return buckets_; }

    void clear() noexcept {
        for (auto& layer : layers_) layer.clear();
    }

private:
    std::size_t cols_ = 0;
    std::size_t rows_ = 0;
    std::size_t buckets_ = 1;
    std::vector<spatial3d::ZBuffer> layers_{};
};

}  // namespace termchart::chart::spatial4d

#endif
