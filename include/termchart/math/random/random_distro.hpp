// random_distro —— math/random_distro.hpp —— 几何分布采样（header-only）
// math/random_distro.hpp —— 几何分布采样（header-only）
#ifndef TERMCHART_MATH_RANDOM_DISTRO_HPP
#define TERMCHART_MATH_RANDOM_DISTRO_HPP

#include <cmath>
#include <cstddef>
#include <span>

#include "termchart/math/geom/aabb.hpp"
#include "termchart/math/geom/polygon.hpp"
#include "termchart/math/random/random.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::math::random {

[[nodiscard]] inline vec::Unit<2, double> sample_disk(Rng& rng, double radius = 1.0) noexcept {
    const double theta = rng.uniform_real(0.0, 2.0 * 3.14159265358979323846);
    const double r = radius * std::sqrt(rng.uniform_real());
    return {r * std::cos(theta), r * std::sin(theta)};
}

[[nodiscard]] inline vec::Unit<2, double> sample_annulus(Rng& rng, double inner,
                                                        double outer) noexcept {
    if (outer <= inner) return {};
    const double theta = rng.uniform_real(0.0, 2.0 * 3.14159265358979323846);
    const double t = rng.uniform_real();
    const double r = std::sqrt(inner * inner + t * (outer * outer - inner * inner));
    return {r * std::cos(theta), r * std::sin(theta)};
}

// 球面均匀采样（Marsaglia），返回单位三维向量。
[[nodiscard]] inline vec::Unit<3, double> sample_sphere(Rng& rng) noexcept {
    for (;;) {
        const double x = rng.uniform_real(-1.0, 1.0);
        const double y = rng.uniform_real(-1.0, 1.0);
        const double s = x * x + y * y;
        if (s >= 1.0 || s == 0.0) continue;
        const double factor = 2.0 * std::sqrt(1.0 - s);
        return {x * factor, y * factor, 1.0 - 2.0 * s};
    }
}

[[nodiscard]] inline vec::Unit<3, double> sample_hemisphere(Rng& rng) noexcept {
    auto v = sample_sphere(rng);
    if (v.z < 0.0) v.z = -v.z;
    return v;
}

// 多边形内均匀采样：包围盒拒绝法 + 射线法。
[[nodiscard]] inline geom::Point2 sample_polygon(Rng& rng,
                                                 std::span<const geom::Point2> points) noexcept {
    if (points.size() < 3) return {};
    geom::Aabb2 box;
    for (const auto& p : points) box.expand(p);
    if (!box.valid) return {};
    for (int attempt = 0; attempt < 1024; ++attempt) {
        const geom::Point2 candidate{rng.uniform_real(box.min.x, box.max.x),
                                     rng.uniform_real(box.min.y, box.max.y)};
        if (geom::point_in_polygon(points, candidate)) return candidate;
    }
    return {};
}

}  // namespace termchart::math::random

#endif  // TERMCHART_MATH_RANDOM_DISTRO_HPP
