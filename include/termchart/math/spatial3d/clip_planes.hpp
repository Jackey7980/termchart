// clip_planes.hpp —— 用户切面集合（剖切/半透明视图，header-only）
//
// 与 frustum 的区别：视锥平面由投影矩阵决定且**不可配置**，用户切面是任意
// 平面、可以多个、可以逐个开关。多个切面之间是**与**关系（都在内侧才保留），
// 与 OpenGL 的 gl_ClipDistance 语义一致。
#ifndef TERMCHART_MATH_SPATIAL3D_CLIP_PLANES_HPP
#define TERMCHART_MATH_SPATIAL3D_CLIP_PLANES_HPP

#include <array>
#include <cstddef>

#include "termchart/math/spatial3d/frustum.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct ClipPlaneSet {
    static constexpr std::size_t kMaxPlanes = 4;

    std::array<Plane3, kMaxPlanes> planes{};
    std::array<bool, kMaxPlanes> enabled{};
    std::size_t count = 0;

    // 加一个切面（保留 normal 正侧）。超上限时返回 false，不覆盖已有切面。
    bool add(const Vec3& normal, double offset) noexcept {
        if (count >= kMaxPlanes) return false;
        planes[count] = Plane3{normal, offset}.normalized();
        enabled[count] = true;
        ++count;
        return true;
    }

    void clear() noexcept {
        count = 0;
        enabled = {};
    }

    void set_enabled(std::size_t index, bool on) noexcept {
        if (index < count) enabled[index] = on;
    }

    [[nodiscard]] bool empty() const noexcept { return count == 0; }

    // -1 = 完全在外，0 = 跨平面，1 = 完全在内。
    [[nodiscard]] int classify(const Vec3& p, double eps = 1e-9) const noexcept {
        bool any_out = false;
        for (std::size_t i = 0; i < count; ++i) {
            if (!enabled[i]) continue;
            const double d = planes[i].signed_distance(p);
            if (d < -eps) any_out = true;
            else if (d <= eps) return 0;
        }
        return any_out ? -1 : 1;
    }

    // 线段裁剪：返回 false 表示整段被裁掉；否则写回裁剪后的端点。
    [[nodiscard]] bool clip_segment(Vec3& a, Vec3& b, double eps = 1e-12) const noexcept {
        for (std::size_t i = 0; i < count; ++i) {
            if (!enabled[i]) continue;
            const Plane3& pl = planes[i];
            const double d0 = pl.signed_distance(a);
            const double d1 = pl.signed_distance(b);
            if (d0 < -eps && d1 < -eps) return false;
            if (d0 < -eps || d1 < -eps) {
                const double denom = d0 - d1;
                if (std::fabs(denom) < eps) return false;
                const double t = d0 / denom;
                const Vec3 hit = a + (b - a) * t;
                if (d0 < 0.0) a = hit;
                else b = hit;
            }
        }
        return true;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CLIP_PLANES_HPP
