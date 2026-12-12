// math/shape/rounded_rect.hpp —— 圆角矩形 / 胶囊 / 弧段采样（header-only）
//
// 只出折线环（CCW，标准数学方向 y 向上），交给 fill_rule 填充或 stroke 描边。
// 半径按 half extent 夹取，半径 <= 0 退化为直角矩形（仍返回环，不返回空）。
// 失败形态：半宽/半高为负视为 0；segments <= 0 时每条角弧只留端点。
#ifndef TERMCHART_MATH_SHAPE_ROUNDED_RECT_HPP
#define TERMCHART_MATH_SHAPE_ROUNDED_RECT_HPP

#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

// 圆弧采样：角度按弧度，含首尾两端，共 segments+1 个点（segments<=0 时两点）。
[[nodiscard]] inline std::vector<Vec2> arc_points(const Vec2& center, double radius,
                                                  double start_angle, double end_angle,
                                                  int segments) {
    const int steps = segments > 0 ? segments : 1;
    std::vector<Vec2> out;
    out.reserve(static_cast<std::size_t>(steps) + 1);
    for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(steps);
        const double angle = start_angle + (end_angle - start_angle) * t;
        out.push_back(Vec2{center.x + radius * std::cos(angle),
                           center.y + radius * std::sin(angle)});
    }
    return out;
}

// 轴对齐圆角矩形：中心 + 半宽/半高 + 圆角半径。返回 CCW 环。
[[nodiscard]] inline std::vector<Vec2> rounded_rect(const Vec2& center, double half_width,
                                                    double half_height, double radius,
                                                    int segments_per_corner = 4) {
    const double hw = half_width > 0.0 ? half_width : 0.0;
    const double hh = half_height > 0.0 ? half_height : 0.0;
    double r = radius > 0.0 ? radius : 0.0;
    if (r > hw) r = hw;
    if (r > hh) r = hh;

    const int segs = segments_per_corner > 0 ? segments_per_corner : 1;
    std::vector<Vec2> ring;
    if (r <= 0.0) {
        ring.push_back(Vec2{center.x + hw, center.y - hh});
        ring.push_back(Vec2{center.x + hw, center.y + hh});
        ring.push_back(Vec2{center.x - hw, center.y + hh});
        ring.push_back(Vec2{center.x - hw, center.y - hh});
        return ring;
    }

    // 四个角心：右下、右上、左上、左下（CCW 顺序）。
    const Vec2 corners[4] = {
        Vec2{center.x + hw - r, center.y - hh + r},
        Vec2{center.x + hw - r, center.y + hh - r},
        Vec2{center.x - hw + r, center.y + hh - r},
        Vec2{center.x - hw + r, center.y - hh + r},
    };
    const double start_angles[4] = {-0.5 * 3.14159265358979323846, 0.0,
                                    0.5 * 3.14159265358979323846,
                                    3.14159265358979323846};
    const double end_angles[4] = {0.0, 0.5 * 3.14159265358979323846,
                                  3.14159265358979323846,
                                  1.5 * 3.14159265358979323846};

    ring.reserve(static_cast<std::size_t>(4 * segs + 4));
    for (int corner = 0; corner < 4; ++corner) {
        const std::vector<Vec2> arc = arc_points(corners[corner], r, start_angles[corner],
                                                 end_angles[corner], segs);
        // 每个角弧的末点与下一个角弧的首点重合，省掉末点避免重复顶点。
        const std::size_t take = (corner == 3) ? arc.size() : arc.size() - 1;
        for (std::size_t i = 0; i < take; ++i) ring.push_back(arc[i]);
    }
    return ring;
}

[[nodiscard]] inline std::vector<Vec2> rounded_rect_bounds(const Vec2& min_corner,
                                                           const Vec2& max_corner, double radius,
                                                           int segments_per_corner = 4) {
    const Vec2 center{(min_corner.x + max_corner.x) * 0.5, (min_corner.y + max_corner.y) * 0.5};
    const double hw = std::abs(max_corner.x - min_corner.x) * 0.5;
    const double hh = std::abs(max_corner.y - min_corner.y) * 0.5;
    return rounded_rect(center, hw, hh, radius, segments_per_corner);
}

// 胶囊：沿线段 a→b 扫掠半径 radius。返回 CCW 环。
[[nodiscard]] inline std::vector<Vec2> capsule(const Vec2& a, const Vec2& b, double radius,
                                               int segments_per_cap = 8) {
    const double r = radius > 0.0 ? radius : 0.0;
    const int segs = segments_per_cap > 0 ? segments_per_cap : 1;
    const Vec2 delta = b - a;
    const double length = delta.length();
    if (r <= 0.0 || length == 0.0) {
        return arc_points(a, r > 0.0 ? r : 0.0, 0.0, 2.0 * 3.14159265358979323846, segs * 2);
    }
    const double angle = std::atan2(delta.y, delta.x);
    const double half_pi = 0.5 * 3.14159265358979323846;
    std::vector<Vec2> ring;
    // 绕 b 半圆：angle-90° → angle+90°
    const std::vector<Vec2> cap_b = arc_points(b, r, angle - half_pi, angle + half_pi, segs);
    ring.insert(ring.end(), cap_b.begin(), cap_b.end());
    // 绕 a 半圆：angle+90° → angle+270°
    const std::vector<Vec2> cap_a = arc_points(a, r, angle + half_pi, angle + 3.0 * half_pi, segs);
    // 首点与 cap_b 末点重合，跳过
    for (std::size_t i = 1; i < cap_a.size(); ++i) ring.push_back(cap_a[i]);
    return ring;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_ROUNDED_RECT_HPP
