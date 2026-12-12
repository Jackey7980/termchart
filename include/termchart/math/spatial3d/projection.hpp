// projection.hpp —— 投影参数包 + NDC 映射（header-only）
//
// 投影"类型"（透视/正交）与"参数"（fovy/aspect/near/far 或 half-extent）在
// 场景里要一起传，所以打成一个包；`to_ndc` 负责 w 除法与视锥内判定。
// 矩阵构造仍然落到 Mat4::perspective_mutable / Mat4::ortho，不重复公式。
#ifndef TERMCHART_MATH_SPATIAL3D_PROJECTION_HPP
#define TERMCHART_MATH_SPATIAL3D_PROJECTION_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"

namespace termchart::math::spatial3d {

enum class ProjectionKind { perspective, orthographic };

// NDC：右手系，x/y ∈ [-1,1]，z ∈ [0,1]（近=0，远=1，与 Mat4::perspective_mutable 一致）。
struct NdcPoint {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    bool inside = false;   // -w ≤ x,y ≤ w 且 0 ≤ z ≤ 1
    bool behind = false;   // w ≤ 0（相机后方/近平面内），此时 x/y/z 无意义
};

struct Projection {
    ProjectionKind kind = ProjectionKind::perspective;
    double fovy_deg = 55.0;     // 透视：垂直视场（角度）
    double aspect = 1.0;        // 宽/高
    double near_plane = 0.1;
    double far_plane = 1000.0;
    double half_width = 1.0;    // 正交：半宽
    double half_height = 1.0;   // 正交：半高

    [[nodiscard]] static Projection perspective_of(double fovy_deg, double aspect, double near_plane,
                                                   double far_plane) noexcept {
        Projection p;
        p.kind = ProjectionKind::perspective;
        p.fovy_deg = fovy_deg;
        p.aspect = aspect;
        p.near_plane = near_plane;
        p.far_plane = far_plane;
        return p;
    }

    [[nodiscard]] static Projection ortho_of(double half_width, double half_height, double near_plane,
                                             double far_plane) noexcept {
        Projection p;
        p.kind = ProjectionKind::orthographic;
        p.half_width = half_width;
        p.half_height = half_height;
        p.near_plane = near_plane;
        p.far_plane = far_plane;
        return p;
    }

    [[nodiscard]] Mat4 matrix() const noexcept {
        if (kind == ProjectionKind::orthographic) {
            return Mat4::ortho(-half_width, half_width, -half_height, half_height, near_plane, far_plane);
        }
        return Mat4::perspective_mutable(fovy_deg * 0.017453292519943295769,
                                         aspect > 0.0 ? aspect : 1.0, near_plane, far_plane);
    }

    // 视空间坐标 -> NDC（含 w 除法与视锥内判定）。
    [[nodiscard]] NdcPoint to_ndc(const Vec3& view_pos) const noexcept {
        const Vec4 clip = matrix().transform_vec4(view_pos);  // Unit<4>：只能下标访问
        NdcPoint r;
        const double w = clip[3];
        if (!(w > 1e-12)) {
            // 正交投影 w 恒为 1；透视投影 w ≤ 0 表示点在相机后方，不可见。
            r.behind = true;
            return r;
        }
        const double inv_w = 1.0 / w;
        r.x = clip[0] * inv_w;
        r.y = clip[1] * inv_w;
        r.z = clip[2] * inv_w;
        r.inside = r.x >= -1.0 && r.x <= 1.0 && r.y >= -1.0 && r.y <= 1.0 && r.z >= 0.0 && r.z <= 1.0;
        return r;
    }

    // 近平面处的半高（透视）；正交直接返回 half_height。给视锥剔除/自动取景用。
    [[nodiscard]] double near_half_height() const noexcept {
        if (kind == ProjectionKind::orthographic) return half_height;
        return std::tan(fovy_deg * 0.017453292519943295769 * 0.5) * near_plane;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_PROJECTION_HPP
