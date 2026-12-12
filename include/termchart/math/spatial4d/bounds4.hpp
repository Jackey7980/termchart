// bounds4.hpp —— 4D 轴对齐包围盒（header-only）
//
// 和 3D 的 Bounds 一样是 [min, max] 逐轴夹持，但 4D 多一个常被忽略的坑：
// 变换后的 AABB 必须用 16 个角点重算，不能只变换 min/max 两个点——旋转会把
// 原先的极值轴互换，只变换两点会得到一个偏小（甚至空）的盒子。
#ifndef TERMCHART_MATH_SPATIAL4D_BOUNDS4_HPP
#define TERMCHART_MATH_SPATIAL4D_BOUNDS4_HPP

#include <array>
#include <cmath>
#include <limits>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

struct Bounds4 {
    Vec4 min{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(),
             std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
    Vec4 max{-std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
             -std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};

    [[nodiscard]] bool empty() const noexcept {
        return !(min[0] <= max[0] && min[1] <= max[1] && min[2] <= max[2] && min[3] <= max[3]);
    }

    void expand(const Vec4& p) noexcept {
        for (std::size_t i = 0; i < 4; ++i) {
            min[i] = std::fmin(min[i], p[i]);
            max[i] = std::fmax(max[i], p[i]);
        }
    }

    void expand(const Bounds4& other) noexcept {
        if (other.empty()) return;
        expand(other.min);
        expand(other.max);
    }

    [[nodiscard]] Vec4 center() const noexcept {
        return (min + max) * 0.5;
    }

    [[nodiscard]] Vec4 size() const noexcept {
        return max - min;
    }

    [[nodiscard]] bool contains(const Vec4& p) const noexcept {
        for (std::size_t i = 0; i < 4; ++i) {
            if (p[i] < min[i] || p[i] > max[i]) return false;
        }
        return true;
    }

    [[nodiscard]] bool overlaps(const Bounds4& o) const noexcept {
        if (empty() || o.empty()) return false;
        for (std::size_t i = 0; i < 4; ++i) {
            if (max[i] < o.min[i] || o.max[i] < min[i]) return false;
        }
        return true;
    }

    [[nodiscard]] Bounds4 intersection(const Bounds4& o) const noexcept {
        Bounds4 r;
        for (std::size_t i = 0; i < 4; ++i) {
            r.min[i] = std::fmax(min[i], o.min[i]);
            r.max[i] = std::fmin(max[i], o.max[i]);
        }
        return r;
    }

    // 超体积：4D 的"体积"是 4 维测度，表面积（3-体积）则是 8 个 3D 盒面之和。
    [[nodiscard]] double hypervolume() const noexcept {
        if (empty()) return 0.0;
        const Vec4 s = size();
        return s[0] * s[1] * s[2] * s[3];
    }

    [[nodiscard]] double surface_volume() const noexcept {
        if (empty()) return 0.0;
        const Vec4 s = size();
        return 2.0 * (s[1] * s[2] * s[3] + s[0] * s[2] * s[3] + s[0] * s[1] * s[3] + s[0] * s[1] * s[2]);
    }

    [[nodiscard]] std::array<Vec4, 16> corners() const noexcept {
        std::array<Vec4, 16> out{};
        for (int i = 0; i < 16; ++i) {
            out[static_cast<std::size_t>(i)] =
                Vec4{((i & 1) != 0) ? max[0] : min[0], ((i & 2) != 0) ? max[1] : min[1],
                     ((i & 4) != 0) ? max[2] : min[2], ((i & 8) != 0) ? max[3] : min[3]};
        }
        return out;
    }

    // 变换后重算：16 角点逐个变换再夹持（理由见文件头）。
    [[nodiscard]] Bounds4 transformed(const Mat5& m) const noexcept {
        Bounds4 out;
        if (empty()) return out;
        for (const Vec4& c : corners()) {
            Vec4 q{};
            for (int i = 0; i < 4; ++i) {
                double acc = 0.0;
                for (int j = 0; j < 4; ++j) acc += m.at(i, j) * c[static_cast<std::size_t>(j)];
                q[static_cast<std::size_t>(i)] = acc;
            }
            out.expand(q);
        }
        return out;
    }

    // 最长轴（用于选择切分平面/分裂轴）。
    [[nodiscard]] int longest_axis() const noexcept {
        const Vec4 s = size();
        int best = 0;
        for (int i = 1; i < 4; ++i) {
            if (s[static_cast<std::size_t>(i)] > s[static_cast<std::size_t>(best)]) best = i;
        }
        return best;
    }
};

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_BOUNDS4_HPP
