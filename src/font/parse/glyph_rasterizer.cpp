// glyph_rasterizer.cpp —— 16.16 定点 + 4x4 超采样的 coverage 光栅器
#include "src/font/parse/glyph_rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/scalar/fixed_point.hpp"

namespace termchart::font::parse::detail {
namespace {

using math::scalar::Fixed16;
using math::scalar::fixed_from_double;

struct Edge {
    Fixed16 x0;
    Fixed16 y0;
    Fixed16 x1;
    Fixed16 y1;
    int dir = 0;
};

[[nodiscard]] bool sample_inside(const std::vector<Edge>& edges, Fixed16 sx, Fixed16 sy) noexcept {
    int winding = 0;
    for (const Edge& e : edges) {
        if ((e.y0 <= sy) == (e.y1 <= sy)) {
            continue;
        }
        const std::int64_t dx = static_cast<std::int64_t>(e.x1) - e.x0;
        const std::int64_t dy = static_cast<std::int64_t>(e.y1) - e.y0;
        const std::int64_t cross_num = dx * (static_cast<std::int64_t>(sy) - e.y0);
        const std::int64_t x_cross = static_cast<std::int64_t>(e.x0) +
                                     (cross_num >= 0 ? (cross_num + dy / 2) / dy
                                                     : -((-cross_num) + (-dy) / 2) / (-dy));
        if (x_cross > sx) {
            winding += e.dir;
        }
    }
    return winding != 0;
}

}  // namespace

Result<TtfGlyph> rasterize_contours(const std::vector<std::vector<Point>>& contours,
                                    double scale, double advance_px) noexcept {
    if (!(scale > 0.0)) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // 展平端点常有 1e-14 级浮点抖动；轴对齐整数坐标必须先吸附，否则
    // floor/ceil 会把包围盒整体外扩一圈，整列像素出现 63/255 的假缝。
    const auto snap = [](double v) noexcept {
        const double r = std::round(v);
        return std::abs(v - r) < 1e-6 ? r : v;
    };
    double min_x = 0.0;
    double min_y = 0.0;
    double max_x = 0.0;
    double max_y = 0.0;
    bool any = false;
    for (const auto& contour : contours) {
        for (const Point& p : contour) {
            const double x = snap(p.x * scale);
            const double y = snap(p.y * scale);
            if (!any) {
                min_x = max_x = x;
                min_y = max_y = y;
                any = true;
            } else {
                min_x = std::min(min_x, x);
                max_x = std::max(max_x, x);
                min_y = std::min(min_y, y);
                max_y = std::max(max_y, y);
            }
        }
    }
    if (!any) {
        TtfGlyph glyph;
        glyph.advance_x = advance_px;
        return glyph;
    }
    const std::int32_t left = static_cast<std::int32_t>(std::floor(min_x)) - 1;
    const std::int32_t top = static_cast<std::int32_t>(std::floor(min_y)) - 1;
    const std::int32_t right = static_cast<std::int32_t>(std::ceil(max_x)) + 1;
    const std::int32_t bottom = static_cast<std::int32_t>(std::ceil(max_y)) + 1;
    if (right - left > 512 || bottom - top > 512 || right <= left || bottom <= top) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<Edge> edges;
    for (const auto& contour : contours) {
        for (std::size_t i = 0; i < contour.size(); ++i) {
            const Point& a = contour[i];
            const Point& b = contour[(i + 1) % contour.size()];
            const Fixed16 x0 = fixed_from_double(snap(a.x * scale));
            const Fixed16 y0 = fixed_from_double(snap(a.y * scale));
            const Fixed16 x1 = fixed_from_double(snap(b.x * scale));
            const Fixed16 y1 = fixed_from_double(snap(b.y * scale));
            if (y0 != y1) {
                edges.push_back(Edge{x0, y0, x1, y1, y1 > y0 ? 1 : -1});
            }
        }
    }
    media::image::Bitmap bitmap(static_cast<std::uint32_t>(right - left),
                                static_cast<std::uint32_t>(bottom - top), 4);
    for (std::uint32_t py = 0; py < bitmap.height(); ++py) {
        for (std::uint32_t px = 0; px < bitmap.width(); ++px) {
            unsigned inside = 0;
            for (unsigned sy = 0; sy < 4; ++sy) {
                for (unsigned sx = 0; sx < 4; ++sx) {
                    const double sample_x = left + static_cast<double>(px) + (sx + 0.5) / 4.0;
                    const double sample_y = top + static_cast<double>(py) + (sy + 0.5) / 4.0;
                    if (sample_inside(edges, fixed_from_double(sample_x),
                                      fixed_from_double(sample_y))) {
                        ++inside;
                    }
                }
            }
            bitmap.set(px, py, 0, 255);
            bitmap.set(px, py, 1, 255);
            bitmap.set(px, py, 2, 255);
            bitmap.set(px, py, 3, static_cast<std::uint8_t>(inside * 255u / 16u));
        }
    }
    TtfGlyph glyph;
    glyph.bitmap = std::move(bitmap);
    glyph.left = left;
    glyph.top = top;
    glyph.advance_x = advance_px;
    return glyph;
}

}  // namespace termchart::font::parse::detail
