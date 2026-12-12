// depth_grid.hpp —— 标量深度缓冲（header-only）
//
// 只存深度，不存像素：深度测试的比较方式与写入策略由调用方指定。三种模式里
// `test_only` 是影子贴图的"光照可见性查询"用的 —— 只问"这个深度能不能过测试"，
// 不改缓冲。
//
// 用 double 而不是 float：深度精度直接决定终端里隐藏线的抖动，而 3.9 的隐藏线
// 判定要跟浮点容差打交道，double 让容差可以稳定取到 1e-9 量级而不被量化噪声淹没。
#ifndef TERMCHART_MATH_SPATIAL3D_DEPTH_GRID_HPP
#define TERMCHART_MATH_SPATIAL3D_DEPTH_GRID_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace termchart::math::spatial3d {

enum class DepthCompare { less, less_equal, greater, greater_equal, always };

namespace detail {

inline bool depth_passes(DepthCompare cmp, double incoming, double stored) noexcept {
    switch (cmp) {
        case DepthCompare::less:
            return incoming < stored;
        case DepthCompare::less_equal:
            return incoming <= stored;
        case DepthCompare::greater:
            return incoming > stored;
        case DepthCompare::greater_equal:
            return incoming >= stored;
        case DepthCompare::always:
            return true;
    }
    return false;
}

}  // namespace detail

struct DepthGrid {
    int width = 0;
    int height = 0;
    std::vector<double> depth;  // w*h，行主序

    DepthGrid() = default;

    DepthGrid(int w, int h, double initial)
        : width(w), height(h),
          depth(static_cast<std::size_t>(std::max(0, w)) * static_cast<std::size_t>(std::max(0, h)),
                initial) {}

    // 清空成初始值：近平面用 -∞（深度越小越近）或 +∞（深度越大越近）由调用方给。
    void clear(double initial = std::numeric_limits<double>::infinity()) {
        std::fill(depth.begin(), depth.end(), initial);
    }

    void resize(int w, int h, double initial = std::numeric_limits<double>::infinity()) {
        width = std::max(0, w);
        height = std::max(0, h);
        depth.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), initial);
    }

    [[nodiscard]] bool contains(int x, int y) const noexcept {
        return x >= 0 && y >= 0 && x < width && y < height;
    }

    [[nodiscard]] std::size_t index(int x, int y) const noexcept {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
               static_cast<std::size_t>(x);
    }

    [[nodiscard]] double at(int x, int y) const {
        if (!contains(x, y)) return std::numeric_limits<double>::infinity();
        return depth[index(x, y)];
    }

    // 只读测试：不改缓冲。
    [[nodiscard]] bool test(int x, int y, double value,
                            DepthCompare cmp = DepthCompare::less) const {
        if (!contains(x, y)) return false;
        return detail::depth_passes(cmp, value, depth[index(x, y)]);
    }

    // 测试 + 写入，返回是否写入（"全通过"语义，不做 alpha 混合）。
    bool write(int x, int y, double value, DepthCompare cmp = DepthCompare::less) {
        if (!contains(x, y)) return false;
        double& slot = depth[index(x, y)];
        if (!detail::depth_passes(cmp, value, slot)) return false;
        slot = value;
        return true;
    }

    // 无条件写（多边形偏移等需要"后写覆盖"的场合）。
    void set(int x, int y, double value) {
        if (contains(x, y)) depth[index(x, y)] = value;
    }

    [[nodiscard]] double min_depth() const {
        double m = std::numeric_limits<double>::infinity();
        for (double v : depth) m = std::fmin(m, v);
        return m;
    }

    [[nodiscard]] double max_depth() const {
        double m = -std::numeric_limits<double>::infinity();
        for (double v : depth) m = std::fmax(m, v);
        return m;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_DEPTH_GRID_HPP
