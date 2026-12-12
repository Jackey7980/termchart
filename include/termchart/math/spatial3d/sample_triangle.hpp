// sample_triangle.hpp —— 三角形在离散网格上的采样（header-only）
//
// 契约（3.8 全组同一条）：**几何进、标量出**。这里不产像素、不产颜色、不产字符，
// 只回答"网格的哪些位置落在三角形里、重心权重是多少"。
//
// 实现：边函数（edge function）半平面判定 + 逐行扫描。逐行先求该行与三条边的交点，
// 得到本行的 x 区间，只在该区间内逐格测重心 —— 这就是"长条裁剪"：
// 窄长三角形不会被展开成整个包围盒的逐格循环。
//
// 重心权重对绕序不敏感：按有向面积归一化后，逆时针/顺时针三角形都直接落在 [0,1]。
#ifndef TERMCHART_MATH_SPATIAL3D_SAMPLE_TRIANGLE_HPP
#define TERMCHART_MATH_SPATIAL3D_SAMPLE_TRIANGLE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/cross2.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

using Vec2 = vec::Vec2;

// 网格上的整数矩形（半开区间 [x0,x1) × [y0,y1)）。
struct GridBounds {
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;

    [[nodiscard]] bool empty() const noexcept { return x1 <= x0 || y1 <= y0; }
    [[nodiscard]] int width() const noexcept { return empty() ? 0 : x1 - x0; }
    [[nodiscard]] int height() const noexcept { return empty() ? 0 : y1 - y0; }
    [[nodiscard]] std::size_t area() const noexcept {
        return static_cast<std::size_t>(width()) * static_cast<std::size_t>(height());
    }
};

// 三角形在 [0,w)×[0,h) 网格上的包围盒，按像素中心取整并夹到网格内。
[[nodiscard]] inline GridBounds triangle_bounds(const Vec2& a, const Vec2& b, const Vec2& c, int w, int h) {
    GridBounds out;
    if (w <= 0 || h <= 0) return out;
    const double minx = std::fmin(a.x, std::fmin(b.x, c.x));
    const double maxx = std::fmax(a.x, std::fmax(b.x, c.x));
    const double miny = std::fmin(a.y, std::fmin(b.y, c.y));
    const double maxy = std::fmax(a.y, std::fmax(b.y, c.y));
    if (!(maxx >= 0.0) || !(maxy >= 0.0) || !(minx < static_cast<double>(w)) ||
        !(miny < static_cast<double>(h))) {
        return out;  // 完全在网格外
    }
    out.x0 = std::max(0, static_cast<int>(std::floor(minx - 0.5)));
    out.y0 = std::max(0, static_cast<int>(std::floor(miny - 0.5)));
    out.x1 = std::min(w, static_cast<int>(std::ceil(maxx + 0.5)));
    out.y1 = std::min(h, static_cast<int>(std::ceil(maxy + 0.5)));
    return out;
}

struct TriangleSampling {
    int width = 0;
    int height = 0;
    GridBounds bounds{};
    std::vector<std::uint8_t> coverage;   // w*h，1 = 像素中心在三角形内
    std::vector<double> bary;             // 可选：w*h*3 重心权重（未覆盖为 0）
    std::vector<std::uint32_t> pixels;    // 被覆盖像素的线性索引（紧凑表，便于逐条带消费）
    double area = 0.0;                    // 三角形有向面积的一半（带符号）

    [[nodiscard]] bool covered(int x, int y) const {
        if (x < 0 || y < 0 || x >= width || y >= height) return false;
        return coverage[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                        static_cast<std::size_t>(x)] != 0;
    }

    [[nodiscard]] double weight(int x, int y, int corner) const {
        if (bary.empty() || x < 0 || y < 0 || x >= width || y >= height) return 0.0;
        const std::size_t id = (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                                static_cast<std::size_t>(x)) *
                                   3 +
                               static_cast<std::size_t>(corner);
        return bary[id];
    }
};

// want_bary = false 时只填 coverage / pixels，省下 w*h*3 的权重缓冲。
inline TriangleSampling sample_triangle(const Vec2& a, const Vec2& b, const Vec2& c, int w, int h,
                                        bool want_bary = true) {
    TriangleSampling out;
    out.width = w;
    out.height = h;
    out.bounds = triangle_bounds(a, b, c, w, h);
    if (out.bounds.empty() || w <= 0 || h <= 0) return out;

    const double area2 = detail::cross2(a, b, c);  // 2 × 有向面积
    out.area = area2 * 0.5;
    if (!(std::fabs(area2) > 1e-300)) return out;  // 退化三角形不覆盖任何像素

    const std::size_t grid_size = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    out.coverage.assign(grid_size, 0);
    if (want_bary) out.bary.assign(grid_size * 3, 0.0);

    const double inv_area2 = 1.0 / area2;
    for (int y = out.bounds.y0; y < out.bounds.y1; ++y) {
        const double py = static_cast<double>(y) + 0.5;
        // 本行与三条边的交点（水平线 py），得到本行的 x 扫描区间。
        double lo = static_cast<double>(out.bounds.x1);
        double hi = static_cast<double>(out.bounds.x0);
        const Vec2 verts[3] = {a, b, c};
        for (int i = 0; i < 3; ++i) {
            const Vec2& p = verts[i];
            const Vec2& q = verts[(i + 1) % 3];
            if ((p.y <= py && q.y >= py) || (q.y <= py && p.y >= py)) {
                const double dy = q.y - p.y;
                if (std::fabs(dy) > 1e-300) {
                    const double t = (py - p.y) / dy;
                    const double x = p.x + (q.x - p.x) * t;
                    lo = std::fmin(lo, x);
                    hi = std::fmax(hi, x);
                } else {
                    lo = std::fmin(lo, std::fmin(p.x, q.x));
                    hi = std::fmax(hi, std::fmax(p.x, q.x));
                }
            }
        }
        if (!(hi >= lo)) continue;
        const int x0 = std::max(out.bounds.x0, static_cast<int>(std::floor(lo - 1.0)));
        const int x1 = std::min(out.bounds.x1, static_cast<int>(std::ceil(hi + 1.0)));
        for (int x = x0; x < x1; ++x) {
            const double px = static_cast<double>(x) + 0.5;
            const Vec2 p{px, py};
            // w0 对应边 (b,c) 的对顶点 a，依此类推。
            const double w0 = detail::cross2(b, c, p) * inv_area2;
            const double w1 = detail::cross2(c, a, p) * inv_area2;
            const double w2 = 1.0 - w0 - w1;
            constexpr double kEps = -1e-9;
            if (w0 < kEps || w1 < kEps || w2 < kEps) continue;
            const std::size_t id = static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                                   static_cast<std::size_t>(x);
            out.coverage[id] = 1;
            out.pixels.push_back(static_cast<std::uint32_t>(id));
            if (want_bary) {
                out.bary[id * 3 + 0] = w0;
                out.bary[id * 3 + 1] = w1;
                out.bary[id * 3 + 2] = w2;
            }
        }
    }
    return out;
}

// 顶点属性（每个角一个标量）按重心权重插值到被覆盖像素。
// 返回长度 w*h 的缓冲，未覆盖像素为 0。
[[nodiscard]] inline std::vector<double> interpolate_attribute(const TriangleSampling& sampling, double va,
                                                               double vb, double vc) {
    std::vector<double> out(static_cast<std::size_t>(sampling.width) *
                                static_cast<std::size_t>(sampling.height),
                            0.0);
    if (sampling.bary.empty()) return out;
    for (std::uint32_t id : sampling.pixels) {
        const std::size_t base = static_cast<std::size_t>(id) * 3;
        out[id] = sampling.bary[base + 0] * va + sampling.bary[base + 1] * vb +
                  sampling.bary[base + 2] * vc;
    }
    return out;
}

// 三个属性的向量版本（例如按顶点位置插值出三维坐标场），步长由调用方控制。
template <typename T, typename Lerp>
void interpolate_attribute(const TriangleSampling& sampling, const T& va, const T& vb, const T& vc,
                           const Lerp& lerp, std::vector<T>& out) {
    out.assign(static_cast<std::size_t>(sampling.width) * static_cast<std::size_t>(sampling.height),
               T{});
    if (sampling.bary.empty()) return;
    for (std::uint32_t id : sampling.pixels) {
        const std::size_t base = static_cast<std::size_t>(id) * 3;
        out[id] = lerp(sampling.bary[base + 0], va, sampling.bary[base + 1], vb,
                       sampling.bary[base + 2], vc);
    }
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SAMPLE_TRIANGLE_HPP
