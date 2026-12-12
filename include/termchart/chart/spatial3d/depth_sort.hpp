// depth_sort.hpp —— 画家算法（保底路径）：稳定远→近排序 + 背面剔除
//
// 只用于半透明混合与深度缓冲超预算后的保底；不透明相交面必须走 zbuffer（5.5）。
// 排序稳定：面心深度相同按插入序，保证逐字节可复现。
#ifndef TERMCHART_CHART_SPATIAL3D_DEPTH_SORT_HPP
#define TERMCHART_CHART_SPATIAL3D_DEPTH_SORT_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::chart::spatial3d {

struct Face3 {
    std::array<Vec3, 3> points{};
    double depth = 0.0;
    std::size_t order = 0;
    Color color{};
};

[[nodiscard]] inline bool back_facing(const Vec3& a, const Vec3& b, const Vec3& c,
                                      const Vec3& eye) noexcept {
    const Vec3 n = math::vec::cross(b - a, c - a);
    return n.dot(eye - a) <= 0.0;
}

// 稳定远→近排序；cull_back=true 时先剔除背面。
inline void depth_sort(std::vector<Face3>& faces, bool cull_back = false,
                       const Vec3& eye = Vec3{0.0, 0.0, 0.0}) {
    if (cull_back) {
        faces.erase(std::remove_if(faces.begin(), faces.end(),
                                   [&](const Face3& f) {
                                       return back_facing(f.points[0], f.points[1], f.points[2], eye);
                                   }),
                    faces.end());
    }
    std::stable_sort(faces.begin(), faces.end(), [](const Face3& a, const Face3& b) {
        if (a.depth != b.depth) return a.depth > b.depth;
        return a.order < b.order;
    });
}

}  // namespace termchart::chart::spatial3d

#endif
