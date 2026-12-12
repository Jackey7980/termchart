// camera_controller.hpp —— 轨道相机交互状态（header-only）
//
// 把"拖拽 = 改方位角/俯仰角、滚轮 = 改距离、右键拖 = 改目标点"这套交互状态
// 从 GUI/TUI 事件处理里抽出来，两端共用同一套手感与限位（俯仰角钳制在
// ±89.9° 避免 up 与视线共线、距离钳制避免穿过目标点）。
//
// 摄像头本身的矩阵构造在 camera.hpp；这里只产出 `Camera` 的 eye/target 参数。
#ifndef TERMCHART_MATH_SPATIAL3D_CAMERA_CONTROLLER_HPP
#define TERMCHART_MATH_SPATIAL3D_CAMERA_CONTROLLER_HPP

#include <cmath>

#include "termchart/math/spatial3d/camera.hpp"

namespace termchart::math::spatial3d {

struct OrbitState {
    double azimuth = 0.8;     // 方位角（弧度，绕 Y 轴）
    double elevation = 0.35;  // 俯仰角（弧度，[-π/2, π/2)）
    double distance = 1.0;    // eye 到 target 的距离（世界单位）
    Vec3 target{};

    static constexpr double kMaxElevation = 1.5690;  // ≈ 89.9°
    static constexpr double kMinDistance = 1e-3;

    // 拖拽：pixels 为屏幕位移，scale 是"每像素多少弧度"（GUI 常用 0.01）。
    void orbit(double dx_pixels, double dy_pixels, double rad_per_pixel = 0.01) noexcept {
        azimuth += dx_pixels * rad_per_pixel;
        elevation = clamp_elevation(elevation + dy_pixels * rad_per_pixel);
    }

    // 滚轮：factor>1 拉远、<1 推近。按乘法缩放，远近手感与当前距离无关。
    void zoom(double factor) noexcept {
        if (!(factor > 0.0)) return;
        distance = std::fmax(kMinDistance, distance * factor);
    }

    // 平移目标点：沿相机的右向/上向移动（这样拖拽方向与画面方向一致）。
    // 水平前向 = (sin az, 0, cos az)，右向 = cross(前向, up) = (-cos az, 0, sin az)。
    void pan(double dx_pixels, double dy_pixels, double world_per_pixel = 0.01) noexcept {
        const Vec3 right{-std::cos(azimuth), 0.0, std::sin(azimuth)};
        const Vec3 up{0.0, 1.0, 0.0};
        target = target + right * (dx_pixels * world_per_pixel) + up * (dy_pixels * world_per_pixel);
    }

    // 转成渲染用的 Camera。cols/rows 只用于推导屏幕宽高比。
    [[nodiscard]] Camera to_camera(double cols, double rows, double fovy_deg = 55.0,
                                   double near_dist = 0.01, double far_dist = 1000.0) const noexcept {
        const double el = clamp_elevation(elevation);
        const Vec3 dir{std::cos(el) * std::sin(azimuth), std::sin(el), std::cos(el) * std::cos(azimuth)};
        Camera cam;
        cam.eye = target + dir * distance;
        cam.target = target;
        cam.up = {0.0, 1.0, 0.0};
        cam.fovy_deg = fovy_deg;
        cam.aspect = rows > 0.0 ? cols / rows : 1.0;
        cam.near = near_dist;
        cam.far = far_dist;
        cam.invalidate();
        return cam;
    }

    [[nodiscard]] static double clamp_elevation(double e) noexcept {
        return std::fmin(kMaxElevation, std::fmax(-kMaxElevation, e));
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CAMERA_CONTROLLER_HPP
