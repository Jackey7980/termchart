// lod.hpp —— 细节层级选择（header-only）
//
// 终端画布的分辨率极低（80×24 起），"远处用更少的点/段"是渲染大点云时唯一
// 有效的降复杂度手段。判据用**屏幕占比**而不是世界距离：距离阈值在改缩放时
// 立刻失效，屏幕占比重算一次就跟着变。
#ifndef TERMCHART_MATH_SPATIAL3D_LOD_HPP
#define TERMCHART_MATH_SPATIAL3D_LOD_HPP

#include <array>
#include <cmath>
#include <cstddef>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

// 层级表：levels[i] 是第 i 级的"降采样步长"（1=全量，2=隔一取一，…）。
// thresholds[i] 是"升到第 i 级"所需的屏幕占比下界（占屏面积比，0~1）。
struct LodTable {
    static constexpr std::size_t kMaxLevels = 4;

    std::array<int, kMaxLevels> stride{1, 2, 4, 8};
    std::array<double, kMaxLevels> thresholds{0.0, 0.25, 0.05, 0.01};  // 递减：占比越小越粗
    std::size_t count = kMaxLevels;

    // 屏幕占比 -> 步长。占比 >= 25% 用全量，<=1% 用最粗一级。
    [[nodiscard]] int select_by_screen_ratio(double ratio) const noexcept {
        if (!(ratio > 0.0) || count == 0) return 1;
        for (std::size_t i = 0; i < count; ++i) {
            if (ratio >= thresholds[i]) return stride[i];
        }
        return stride[count - 1];
    }

    // 世界尺寸 -> 屏幕占比（竖直方向）。fovy 用角度；dist 是到相机的距离。
    [[nodiscard]] static double screen_ratio(double world_extent, double dist, double fovy_deg) noexcept {
        if (!(dist > 1e-9) || !(world_extent > 0.0)) return 1.0;
        const double half_h = std::tan(fovy_deg * 0.017453292519943295769 * 0.5) * dist;
        if (!(half_h > 1e-12)) return 1.0;
        const double ratio = (world_extent * 0.5) / half_h;
        return ratio > 1.0 ? 1.0 : ratio;
    }

    // 便捷：直接由"包围球 + 相机距离"取步长。
    [[nodiscard]] int select(double radius, double dist, double fovy_deg) const noexcept {
        return select_by_screen_ratio(screen_ratio(radius * 2.0, dist, fovy_deg));
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_LOD_HPP
