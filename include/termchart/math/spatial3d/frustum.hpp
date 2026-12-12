// frustum.hpp —— 视锥 6 平面 + 剔除判定（header-only）
//
// 平面从**行主序** view-projection 矩阵直接抽出（Gribb–Hartmann）：行主序下
// "第 4 列 ± 第 i 列"给出 6 个平面，不需要转置。抽出的平面法线指向锥内，
// 因此 `signed_distance >= 0` 表示"在内侧"。
//
// 剔除是保守的：返回 false 只表示"确定不可见"，仍可能漏掉真正不可见的物体
// （盒子只测中心与半径，不做逐角点），这符合渲染里对剔除的惯例要求。
#ifndef TERMCHART_MATH_SPATIAL3D_FRUSTUM_HPP
#define TERMCHART_MATH_SPATIAL3D_FRUSTUM_HPP

#include <array>
#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/sphere.hpp"

namespace termchart::math::spatial3d {

// 3D 平面：normal·p + offset = 0，法线指向"内侧"。
struct Plane3 {
    Vec3 normal{0.0, 1.0, 0.0};
    double offset = 0.0;

    [[nodiscard]] double signed_distance(const Vec3& p) const noexcept {
        return normal.dot(p) + offset;
    }

    [[nodiscard]] Plane3 normalized() const noexcept {
        const double len = normal.length();
        if (!(len > 1e-15)) return *this;
        return {normal * (1.0 / len), offset / len};
    }

    // 平面翻转（法线取反、offset 取反）。
    [[nodiscard]] Plane3 flipped() const noexcept { return {normal * -1.0, -offset}; }
};

struct Frustum {
    enum Side : int { left = 0, right = 1, bottom = 2, top = 3, near_plane = 4, far_plane = 5 };
    std::array<Plane3, 6> planes{};
    bool valid = false;

    // 从 view-projection 矩阵抽取 6 个平面（行主序）。
    [[nodiscard]] static Frustum from_view_projection(const Mat4& vp) noexcept {
        Frustum f;
        auto row = [&vp](int r, int c) { return vp.at(r, c); };
        for (int i = 0; i < 6; ++i) {
            const int r = i / 2;          // 0=x, 1=y, 2=z
            const double s = (i % 2 == 0) ? 1.0 : -1.0;   // 偶数取 m3+m_i（内侧），奇数取 m3-m_i
            const Vec3 n{row(0, 3) + s * row(0, r), row(1, 3) + s * row(1, r),
                         row(2, 3) + s * row(2, r)};
            const double d = row(3, 3) + s * row(3, r);
            f.planes[static_cast<std::size_t>(i)] = Plane3{n, d}.normalized();
        }
        f.valid = true;
        return f;
    }

    [[nodiscard]] bool contains(const Vec3& p) const noexcept {
        for (const Plane3& pl : planes) {
            if (pl.signed_distance(p) < 0.0) return false;
        }
        return valid;
    }

    // 球剔除：球心到平面的有符号距离 < -r 即完全在外。
    [[nodiscard]] bool visible(const Sphere3& s) const noexcept {
        if (!valid) return true;  // 未初始化视锥视为"全都可见"，绝不误剔除
        for (const Plane3& pl : planes) {
            if (pl.signed_distance(s.center) < -s.radius) return false;
        }
        return true;
    }

    // 盒剔除：每个平面只测"最靠外侧的那个角"（中心 - 半长的加权和）。
    [[nodiscard]] bool visible_box(const Vec3& center, const Vec3& half_extents) const noexcept {
        if (!valid) return true;
        for (const Plane3& pl : planes) {
            const double r = std::fabs(pl.normal.x) * half_extents.x +
                             std::fabs(pl.normal.y) * half_extents.y +
                             std::fabs(pl.normal.z) * half_extents.z;
            if (pl.signed_distance(center) < -r) return false;
        }
        return true;
    }

    // 视锥到点的最近平面距离（用于 LOD/排序，正值=在内侧）。
    [[nodiscard]] double min_distance(const Vec3& p) const noexcept {
        double best = 1e300;
        for (const Plane3& pl : planes) best = std::fmin(best, pl.signed_distance(p));
        return best;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_FRUSTUM_HPP
