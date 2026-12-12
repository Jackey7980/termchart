// projection4d.hpp —— 4D → 3D/2D 投影（header-only）
//
// 4D 透视没有"眼睛在某个点"的直观几何，但公式与 3D 完全同构：观察者站在
// w = +d 处看向 w = 0，把点沿 w 方向压到 w = 0 的"视网膜"上：
//     (x,y,z,w) → (x,y,z) · d / (d − w)
// d − w ≤ 0 表示点落在观察者身后或在视网膜平面上，必须判为不可见（否则会翻号）。
#ifndef TERMCHART_MATH_SPATIAL4D_PROJECTION4D_HPP
#define TERMCHART_MATH_SPATIAL4D_PROJECTION4D_HPP

#include <cmath>

#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/vec/vec2.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial4d {

using Vec2 = vec::Vec2;
using Vec3 = vec::Vec3;

// 4 维齐次变换作用在 Vec4 上（只取左上 4×4）。
[[nodiscard]] inline Vec4 project4d_apply(const Mat5& m, const Vec4& p) noexcept {
    Vec4 out{};
    for (int i = 0; i < 4; ++i) {
        double acc = 0.0;
        for (int j = 0; j < 4; ++j) acc += m.at(i, j) * p[static_cast<std::size_t>(j)];
        out[static_cast<std::size_t>(i)] = acc;
    }
    return out;
}

struct Projection4d {
    Mat5 view;                  // 世界 → 相机（4D）
    double distance = 3.0;      // 观察者所在 w = +distance
    double scale = 1.0;         // 投影后整体缩放
    bool perspective = true;    // false 时退化为正交（直接丢 w）
};

struct Projected4d {
    Vec3 point{};
    bool visible = false;
};

[[nodiscard]] inline Projected4d project4d(const Projection4d& proj, const Vec4& world) noexcept {
    const Vec4 cam = project4d_apply(proj.view, world);
    Projected4d out;
    if (!proj.perspective) {
        out.point = Vec3{cam[0] * proj.scale, cam[1] * proj.scale, cam[2] * proj.scale};
        out.visible = true;
        return out;
    }
    const double denom = proj.distance - cam[3];
    if (!(denom > 1e-9)) return out;  // 身后/视网膜平面上：不可见，别算出翻号的点
    const double k = proj.distance * proj.scale / denom;
    out.point = Vec3{cam[0] * k, cam[1] * k, cam[2] * k};
    out.visible = true;
    return out;
}

// 再投到二维屏面：正交看掉 z，透视同理（3D 屏幕坐标的世界仍然按 3D 相机看）。
[[nodiscard]] inline Vec2 project4d_screen(const Projected4d& p, double scale = 1.0) noexcept {
    return Vec2{p.point.x * scale, p.point.y * scale};
}

// 4D 视锥的近裁剪：对线段 (a,b) 求出仍在 d − w > 0 一侧的参数区间。
// 返回 false 表示整段都不可见；否则 t0/t1 是保留的 [0,1] 子区间。
[[nodiscard]] inline bool clip_segment4d(const Projection4d& proj, const Vec4& a, const Vec4& b,
                                        double& t0, double& t1) noexcept {
    if (!proj.perspective) {
        t0 = 0.0;
        t1 = 1.0;
        return true;
    }
    const Vec4 ca = project4d_apply(proj.view, a);
    const Vec4 cb = project4d_apply(proj.view, b);
    const double fa = proj.distance - ca[3];  // > 0 可见
    const double fb = proj.distance - cb[3];
    if (fa <= 0.0 && fb <= 0.0) return false;
    t0 = 0.0;
    t1 = 1.0;
    if (fa <= 0.0) t0 = fa / (fa - fb);
    else if (fb <= 0.0) t1 = fa / (fa - fb);
    return t0 < t1;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_PROJECTION4D_HPP
