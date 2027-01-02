// depth —— depth.hpp —— 4D 深度键：先按 w 分层，层内按 z；稳定排序保底路径
// depth.hpp —— 4D 深度键：先按 w 分层，层内按 z；稳定排序保底路径
#ifndef TERMCHART_CHART_SPATIAL4D_DEPTH_HPP
#define TERMCHART_CHART_SPATIAL4D_DEPTH_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "termchart/math/vec/vec4.hpp"

namespace termchart::chart::spatial4d {

using math::vec::Vec4;

struct DepthKey {
    std::uint16_t w = 0;  // 高 16 位：第 4 维层
    std::uint16_t z = 0;  // 低 16 位：层内深度

    [[nodiscard]] constexpr std::uint32_t value() const noexcept {
        return (static_cast<std::uint32_t>(w) << 16) | z;
    }
    [[nodiscard]] constexpr bool operator<(const DepthKey& o) const noexcept {
        return value() < o.value();
    }
};

[[nodiscard]] inline DepthKey depth_key(const Vec4& p, double wmin, double wmax, double zmin,
                                        double zmax) noexcept {
    const auto q = [](double v, double lo, double hi) {
        if (!(hi > lo)) return std::uint16_t{0};
        const double t = std::clamp((v - lo) / (hi - lo), 0.0, 1.0);
        return static_cast<std::uint16_t>(t * 65535.0);
    };
    return DepthKey{q(p[3], wmin, wmax), q(p[2], zmin, zmax)};
}

struct Face4 {
    std::array<Vec4, 3> points{};
    DepthKey key{};
    std::size_t order = 0;
};

// 稳定远→近：w 层号大者先画，同层 z 大者先画，完全相同按插入序。
inline void depth_sort4(std::vector<Face4>& faces) {
    std::stable_sort(faces.begin(), faces.end(), [](const Face4& a, const Face4& b) {
        if (a.key.value() != b.key.value()) return a.key.value() > b.key.value();
        return a.order < b.order;
    });
}

}  // namespace termchart::chart::spatial4d

#endif
