// clipbox.hpp —— 剖切盒：六面裁剪（线段参数裁剪）+ 截面封盖
//
// 只裁几何，不做投影；被完全裁掉的图元由调用方跳过，截面封盖返回四个角点。
#ifndef TERMCHART_CHART_SPATIAL3D_CLIPBOX_HPP
#define TERMCHART_CHART_SPATIAL3D_CLIPBOX_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::chart::spatial3d {

struct ClipBox {
    Vec3 lo{};
    Vec3 hi{};

    [[nodiscard]] bool contains(const Vec3& p) const noexcept {
        return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z &&
               p.z <= hi.z;
    }

    // Liang-Barsky 三维参数裁剪：返回线段在盒内的 [t0,t1]，无交返回 nullopt。
    [[nodiscard]] std::optional<std::pair<double, double>> clip(const Vec3& a,
                                                                const Vec3& b) const noexcept {
        double t0 = 0.0;
        double t1 = 1.0;
        const double d[3] = {b.x - a.x, b.y - a.y, b.z - a.z};
        const double p[3] = {a.x, a.y, a.z};
        const double lo_v[3] = {lo.x, lo.y, lo.z};
        const double hi_v[3] = {hi.x, hi.y, hi.z};
        for (int axis = 0; axis < 3; ++axis) {
            if (std::fabs(d[axis]) < 1e-12) {
                if (p[axis] < lo_v[axis] || p[axis] > hi_v[axis]) return std::nullopt;
                continue;
            }
            double ta = (lo_v[axis] - p[axis]) / d[axis];
            double tb = (hi_v[axis] - p[axis]) / d[axis];
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta);
            t1 = std::min(t1, tb);
            if (t0 > t1) return std::nullopt;
        }
        return std::make_pair(t0, t1);
    }

    // 截面封盖：给定切平面轴与位置，返回盒截面四角（逆时针）。
    [[nodiscard]] std::array<Vec3, 4> cap(int axis, double value) const noexcept {
        const double v = util::clamp<double>(value, axis == 0 ? lo.x : axis == 1 ? lo.y : lo.z,
                                             axis == 0 ? hi.x : axis == 1 ? hi.y : hi.z);
        if (axis == 0) {
            return {Vec3{v, lo.y, lo.z}, Vec3{v, hi.y, lo.z}, Vec3{v, hi.y, hi.z}, Vec3{v, lo.y, hi.z}};
        }
        if (axis == 1) {
            return {Vec3{lo.x, v, lo.z}, Vec3{hi.x, v, lo.z}, Vec3{hi.x, v, hi.z}, Vec3{lo.x, v, hi.z}};
        }
        return {Vec3{lo.x, lo.y, v}, Vec3{hi.x, lo.y, v}, Vec3{hi.x, hi.y, v}, Vec3{lo.x, hi.y, v}};
    }
};

}  // namespace termchart::chart::spatial3d

#endif
