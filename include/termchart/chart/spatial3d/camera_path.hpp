// camera_path —— camera_path.hpp —— 相机关键帧：位置线性、朝向 slerp；匀速需按弧长重参数化
// camera_path.hpp —— 相机关键帧：位置线性、朝向 slerp；匀速需按弧长重参数化
#ifndef TERMCHART_CHART_SPATIAL3D_CAMERA_PATH_HPP
#define TERMCHART_CHART_SPATIAL3D_CAMERA_PATH_HPP

#include <algorithm>
#include <cmath>
#include <vector>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/math/spatial3d/camera.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::chart::spatial3d {

struct CameraKey {
    double t = 0.0;
    Vec3 eye{};
    Vec3 target{};
    Vec3 up{0.0, 1.0, 0.0};
};

[[nodiscard]] inline Vec3 slerp_dir(const Vec3& a, const Vec3& b, double k) noexcept {
    const Vec3 u = a.length() > 1e-12 ? a / a.length() : Vec3{1.0, 0.0, 0.0};
    Vec3 v = b.length() > 1e-12 ? b / b.length() : u;
    double dot = util::clamp<double>(u.dot(v), -1.0, 1.0);
    if (dot < 0.0) {
        v = v * -1.0;
        dot = -dot;
    }
    const double theta = std::acos(dot);
    if (theta < 1e-6) return u + (v - u) * k;
    const double s = std::sin(theta);
    return u * (std::sin((1.0 - k) * theta) / s) + v * (std::sin(k * theta) / s);
}

// 按时间线性查找两帧，帧内位置 lerp、朝向 slerp。时间倒流时钳到首帧。
[[nodiscard]] inline Camera sample_camera(const std::vector<CameraKey>& keys, double t) {
    Camera cam;
    if (keys.empty()) return cam;
    if (keys.size() == 1 || t <= keys.front().t) {
        cam.eye = keys.front().eye;
        cam.target = keys.front().target;
        cam.up = keys.front().up;
        return cam;
    }
    if (t >= keys.back().t) {
        cam.eye = keys.back().eye;
        cam.target = keys.back().target;
        cam.up = keys.back().up;
        return cam;
    }
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (t > keys[i].t) continue;
        const double span = keys[i].t - keys[i - 1].t;
        const double k = span > 0.0 ? util::clamp<double>((t - keys[i - 1].t) / span, 0.0, 1.0) : 0.0;
        cam.eye = keys[i - 1].eye + (keys[i].eye - keys[i - 1].eye) * k;
        cam.target = keys[i - 1].target + (keys[i].target - keys[i - 1].target) * k;
        cam.up = slerp_dir(keys[i - 1].up, keys[i].up, k);
        return cam;
    }
    return cam;
}

}  // namespace termchart::chart::spatial3d

#endif
