// camera4.hpp —— 4D→3D 透视投影（header-only，"除以 W"的齐次除法）
//
// 4D 管线第一阶段的世界→3D：把 4D 相机架在第 4 轴（W）上、看向原点，对 Vec4
// 做透视除法，产出 spatial3d::Vec3（交给 3D 轨道相机做第二阶段 3D→2D）。
// spatial3d::Camera 吃 Vec3 出画布坐标，本结构吃 Vec4 出 Vec3——串起来即完整
// 4D→2D 链。3D 向量语义归 spatial3d，两者同在 L1 math，依赖方向合法。
#ifndef TERMCHART_MATH_SPATIAL4D_CAMERA4_HPP
#define TERMCHART_MATH_SPATIAL4D_CAMERA4_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"  // spatial3d::Vec3
#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

constexpr double kDeg2Rad = 0.017453292519943295769;  // π/180（与 spatial3d 同值）

// 4D→3D 投影结果。xyz 即投影到的 3D 点；w_view 是相机空间深度
// （distance - w，越大越远），供着色/调试；visible 表示位于相机前方且
// 不在近裁剪面之内。
struct Projected4 {
    spatial3d::Vec3 xyz{};
    double w_view = 0.0;
    bool visible = false;
};

struct Camera4 {
    double distance = 3.0;  // 4D 相机置于 +W 轴、距原点 distance，看向 -W（朝原点）
    double focal = 2.0;     // W 向焦距：投影缩放 = focal / w_view（越大视野越窄）
    double near = 0.1;      // 近裁剪：w_view 的下界（含）以外的点不可见

    // 透视除以 W：先把点移到相机前方深度 w_view = distance - p.w，再按
    // focal / w_view 缩放 xyz。w_view <= near（相机处、后方或太近）→ 不可见，
    // 避免除出巨大/负值坐标（与 spatial3d::Camera 的 w<=0 早退同思路）。
    [[nodiscard]] Projected4 project(const Vec4& p) const noexcept {
        Projected4 r;
        const double w_view = distance - p[3];
        if (!(w_view > near)) {
            return r;  // NaN 也走这里：!(NaN>near) 为真
        }
        const double k = focal / w_view;
        r.xyz = spatial3d::Vec3{p[0] * k, p[1] * k, p[2] * k};
        r.w_view = w_view;
        r.visible = true;
        return r;
    }
};

// 由 W 向垂直视场角推焦距：f = 1 / tan(fov/2)，与 spatial3d 透视的 f 同式。
// fov_deg 越小视野越窄、焦距越大（放大）；60° → ≈1.732。
inline double focal_from_fov_deg(double fov_deg) noexcept {
    return 1.0 / std::tan(fov_deg * kDeg2Rad / 2.0);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_CAMERA4_HPP
