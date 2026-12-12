// texture.hpp —— 标量贴图采样（header-only）
//
// 3.8 的贴图是**标量场**：一张 double 网格 + 采样方式。不给 RGB —— 颜色属于
// core::Rgb / color 层，这里只提供"采一个数"的算术。上层要三通道就调三次或自己封装。
//
// 覆盖：最近邻 / 双线性 / 三线性（mip 链），clamp / repeat / mirror 三种环绕，
// 以及按屏幕空间导数选 mip 层（避免远处闪烁）。
#ifndef TERMCHART_MATH_SPATIAL3D_TEXTURE_HPP
#define TERMCHART_MATH_SPATIAL3D_TEXTURE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::math::spatial3d {

enum class WrapMode { clamp, repeat, mirror };

// 非拥有的只读视图：调用方保证 data 在采样期有效且长度为 width*height。
struct TextureView {
    const double* data = nullptr;
    int width = 0;
    int height = 0;

    [[nodiscard]] bool valid() const noexcept {
        return data != nullptr && width > 0 && height > 0;
    }

    [[nodiscard]] double texel(int x, int y) const noexcept {
        return data[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                    static_cast<std::size_t>(x)];
    }
};

namespace detail {

// 归一化坐标 → 格坐标。返回 [0, size) 内的实数（双线性用）。
inline double wrap_coord(double t, WrapMode mode, int size) {
    const double s = static_cast<double>(size);
    switch (mode) {
        case WrapMode::clamp:
            return std::clamp(t, 0.0, s);
        case WrapMode::repeat: {
            double r = t - std::floor(t / s) * s;
            if (r < 0.0) r += s;
            return r;
        }
        case WrapMode::mirror: {
            const double period = 2.0 * s;
            double r = t - std::floor(t / period) * period;
            if (r < 0.0) r += period;
            return (r > s) ? (period - r) : r;
        }
    }
    return t;
}

inline int clamp_index(int i, int size) { return std::clamp(i, 0, size - 1); }

}  // namespace detail

// 最近邻：u,v ∈ [0,1] 归一化。
[[nodiscard]] inline double sample_nearest(const TextureView& tex, double u, double v,
                                           WrapMode mode = WrapMode::clamp) {
    if (!tex.valid()) return 0.0;
    const double x = detail::wrap_coord(u * static_cast<double>(tex.width) - 0.5, mode, tex.width);
    const double y = detail::wrap_coord(v * static_cast<double>(tex.height) - 0.5, mode, tex.height);
    const int ix = detail::clamp_index(static_cast<int>(std::floor(x + 0.5)), tex.width);
    const int iy = detail::clamp_index(static_cast<int>(std::floor(y + 0.5)), tex.height);
    return tex.texel(ix, iy);
}

// 双线性：边缘按 wrap 模式取邻格，避免 clamp 下的"边缘拖尾"。
[[nodiscard]] inline double sample_bilinear(const TextureView& tex, double u, double v,
                                            WrapMode mode = WrapMode::clamp) {
    if (!tex.valid()) return 0.0;
    const double x = detail::wrap_coord(u * static_cast<double>(tex.width) - 0.5, mode, tex.width);
    const double y = detail::wrap_coord(v * static_cast<double>(tex.height) - 0.5, mode, tex.height);
    const double fx = x - std::floor(x);
    const double fy = y - std::floor(y);
    const int x0 = detail::clamp_index(static_cast<int>(std::floor(x)), tex.width);
    const int y0 = detail::clamp_index(static_cast<int>(std::floor(y)), tex.height);
    const int x1 = detail::clamp_index(static_cast<int>(std::floor(x)) + 1, tex.width);
    const int y1 = detail::clamp_index(static_cast<int>(std::floor(y)) + 1, tex.height);
    const double v00 = tex.texel(x0, y0);
    const double v10 = tex.texel(x1, y0);
    const double v01 = tex.texel(x0, y1);
    const double v11 = tex.texel(x1, y1);
    const double bottom = v00 + (v10 - v00) * fx;
    const double top = v01 + (v11 - v01) * fx;
    return bottom + (top - bottom) * fy;
}

// mip 链：level 0 为原图，逐级 2×2 平均；奇数尺寸向下取整（(n+1)/2 向上更稳，
// 这里取 max(1, n/2) 以保持与常见实现的层数一致）。
struct MipChain {
    std::vector<std::vector<double>> levels;
    std::vector<int> widths;
    std::vector<int> heights;

    [[nodiscard]] std::size_t level_count() const noexcept { return levels.size(); }

    [[nodiscard]] TextureView view(std::size_t level) const {
        if (level >= levels.size()) return {};
        return TextureView{levels[level].data(), widths[level], heights[level]};
    }
};

inline MipChain build_mip_chain(const double* data, int width, int height) {
    MipChain chain;
    if (data == nullptr || width <= 0 || height <= 0) return chain;
    chain.levels.emplace_back(data, data + static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    chain.widths.push_back(width);
    chain.heights.push_back(height);

    while (chain.widths.back() > 1 || chain.heights.back() > 1) {
        const int pw = chain.widths.back();
        const int ph = chain.heights.back();
        const int nw = std::max(1, pw / 2);
        const int nh = std::max(1, ph / 2);
        const std::vector<double>& prev = chain.levels.back();
        std::vector<double> next(static_cast<std::size_t>(nw) * static_cast<std::size_t>(nh), 0.0);
        for (int y = 0; y < nh; ++y) {
            for (int x = 0; x < nw; ++x) {
                const int sx0 = std::min(pw - 1, x * 2);
                const int sy0 = std::min(ph - 1, y * 2);
                const int sx1 = std::min(pw - 1, x * 2 + 1);
                const int sy1 = std::min(ph - 1, y * 2 + 1);
                const auto at = [&prev, pw](int xx, int yy) {
                    return prev[static_cast<std::size_t>(yy) * static_cast<std::size_t>(pw) +
                                static_cast<std::size_t>(xx)];
                };
                next[static_cast<std::size_t>(y) * static_cast<std::size_t>(nw) +
                     static_cast<std::size_t>(x)] =
                    0.25 * (at(sx0, sy0) + at(sx1, sy0) + at(sx0, sy1) + at(sx1, sy1));
            }
        }
        chain.levels.push_back(std::move(next));
        chain.widths.push_back(nw);
        chain.heights.push_back(nh);
    }
    return chain;
}

// 三线性：在 level 与 level+1 之间线性混合（双线性各采一次）。
[[nodiscard]] inline double sample_trilinear(const MipChain& chain, double u, double v, double lod,
                                             WrapMode mode = WrapMode::repeat) {
    if (chain.levels.empty()) return 0.0;
    const double max_lod = static_cast<double>(chain.level_count() - 1);
    const double clamped = std::clamp(lod, 0.0, max_lod);
    const int l0 = static_cast<int>(std::floor(clamped));
    const int l1 = std::min(l0 + 1, static_cast<int>(chain.level_count()) - 1);
    const double frac = clamped - static_cast<double>(l0);
    const double a = sample_bilinear(chain.view(static_cast<std::size_t>(l0)), u, v, mode);
    if (l1 == l0 || frac <= 0.0) return a;
    const double b = sample_bilinear(chain.view(static_cast<std::size_t>(l1)), u, v, mode);
    return a + (b - a) * frac;
}

// 按屏幕空间 UV 导数选 mip 层：LOD = log2(单像素覆盖的贴图格数)。
[[nodiscard]] inline double select_lod(double du_dx, double dv_dx, double du_dy, double dv_dy,
                                       int base_width, int base_height) {
    const double dx =
        std::hypot(du_dx * static_cast<double>(base_width), dv_dx * static_cast<double>(base_height));
    const double dy =
        std::hypot(du_dy * static_cast<double>(base_width), dv_dy * static_cast<double>(base_height));
    const double footprint = std::fmax(dx, dy);
    if (!(footprint > 1e-12)) return 0.0;
    return std::fmax(0.0, std::log2(footprint));
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TEXTURE_HPP
