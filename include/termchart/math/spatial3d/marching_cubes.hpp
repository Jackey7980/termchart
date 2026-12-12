// marching_cubes.hpp —— 等值面提取入口（header-only）
//
// 本库的 marching cubes 走**立方体→6 四面体分解**（实现见 `marching_tetrahedra.hpp`），
// 不内嵌 256 项三角形查表。取舍写清：
//   · 收益：零查表（头文件里没有上千行表数据）、无"歧义面"（经典 MC 的 6 个
//     歧义构型需要额外判定才能不裂洞）、代码量与维护成本低一个数量级。
//   · 代价：三角形数量约为经典 MC 的 2 倍。终端画布的分辨率下这个代价无关紧要，
//     点云/体素规模也撑不到需要省那一半三角形的量级。
// 需要严格经典 MC 拓扑（如与外部工具逐三角对比）时应另写带表的实现，不要改这里。
#ifndef TERMCHART_MATH_SPATIAL3D_MARCHING_CUBES_HPP
#define TERMCHART_MATH_SPATIAL3D_MARCHING_CUBES_HPP

#include "termchart/math/spatial3d/marching_tetrahedra.hpp"

namespace termchart::math::spatial3d {

// 提取 |values - iso| == 0 的等值面。
[[nodiscard]] inline Mesh3 marching_cubes(const VolumeGrid& grid, double iso) {
    return march_tetrahedra(grid, iso);
}

// 由 SDF 采样结果提取零等值面（`sdf.hpp` 的常见组合用法）。
template <typename FieldFn>
[[nodiscard]] Mesh3 marching_cubes_from_field(FieldFn&& field, std::size_t nx, std::size_t ny, std::size_t nz,
                                              const Vec3& origin, const Vec3& spacing, double iso = 0.0) {
    VolumeGrid grid(nx, ny, nz, origin, spacing);
    for (std::size_t z = 0; z < nz; ++z) {
        for (std::size_t y = 0; y < ny; ++y) {
            for (std::size_t x = 0; x < nx; ++x) {
                grid.at(x, y, z) = field(grid.to_world(static_cast<double>(x), static_cast<double>(y),
                                                       static_cast<double>(z)));
            }
        }
    }
    return marching_cubes(grid, iso);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MARCHING_CUBES_HPP
