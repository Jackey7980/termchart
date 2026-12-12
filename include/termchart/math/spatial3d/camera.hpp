// camera.hpp —— 3D 轨道相机 + 透视投影到画布坐标（header-only）
//
// 设计取舍：3D 渲染**不**自造 z-buffer/终端光栅器，而是把 3D 点投影到 2D 画布
// 坐标后，作为 Scene 图元交给已有的 Scene→Canvas（braille/halfblock）管线。
// 深度只决定着色（近亮远暗），以最低成本获得可辨识的立体感。
//
// 矩阵缓存：view/projection/view-projection 只在相机参数变化时重算一次；
// 一个散点/曲面里的成千上万次 project 不再重复建矩阵。`project_batch` 是
// 批量入口，语义与逐个调用 `project` 完全一致。
#ifndef TERMCHART_MATH_SPATIAL3D_CAMERA_HPP
#define TERMCHART_MATH_SPATIAL3D_CAMERA_HPP

#include <cstddef>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

constexpr double kDeg2Rad = 0.017453292519943295769;  // π/180

struct Projected {
    double x = 0.0;       // 画布列坐标
    double y = 0.0;       // 画布行坐标
    double depth = 0.0;   // 归一化深度：0=最近，1=最远，供着色
    bool visible = false;  // 在视锥内且位于相机前方
};

struct Camera {
    Vec3 eye{0.0, 0.0, 5.0};
    Vec3 target{0.0, 0.0, 0.0};
    Vec3 up{0.0, 1.0, 0.0};
    double fovy_deg = 55.0;
    double aspect = 1.0;  // vw / vh
    double near = 0.1;
    double far = 100.0;

    // 参数改了就叫一次 invalidate，投影时重建缓存（改字段后忘记调也可，投影入口
    // 会用 dirty 标记兜底；直接写 eye/target 的既有代码仍正确，只是多算一次）。
    void invalidate() const noexcept { dirty_ = true; }

    // 以 target 为中心、按方位角/仰角/距离摆放 eye。
    void orbit(double azimuth_deg, double elevation_deg, double distance) noexcept {
        const double az = azimuth_deg * kDeg2Rad;
        const double el = elevation_deg * kDeg2Rad;
        const double ce = std::cos(el);
        eye = target + Vec3{ce * std::sin(az), std::sin(el), ce * std::cos(az)} * distance;
        dirty_ = true;
    }

    // 从 eye 看向 target（保持 up）。
    void look_at(const Vec3& eye_pos, const Vec3& target_pos) noexcept {
        eye = eye_pos;
        target = target_pos;
        dirty_ = true;
    }

    // 相机正交基：right / up / forward（forward = target - eye，归一化）。
    struct Basis {
        Vec3 right;
        Vec3 up;
        Vec3 forward;
    };

    [[nodiscard]] Basis basis() const noexcept {
        const Vec3 fwd = (target - eye).normalized();
        Vec3 up_used = up;
        if (std::fabs(fwd.dot(up_used)) > 0.999) {
            up_used = Vec3{0.0, 0.0, 1.0};
        }
        const Vec3 r = cross(fwd, up_used).normalized();
        const Vec3 u = cross(r, fwd);
        return {r, u, fwd};
    }

    // 世界坐标 → 画布坐标。vw/vh 为画布尺寸（格）。
    [[nodiscard]] Projected project(const Vec3& world, double vw, double vh) const noexcept {
        ensure();
        const Vec3 clip = vp_.transform(world);
        const double w = vp_.clip_w(world);  // 透视矩阵 clip.w = -z_view
        if (w <= 0.0) {
            return {};  // 相机后方
        }
        const double invw = 1.0 / w;
        const double ndcx = clip.x * invw;
        const double ndcy = clip.y * invw;
        const double ndcz = clip.z * invw;
        if (ndcz < -1.0 || ndcz > 1.0) {
            return {};  // 超出近/远裁剪面
        }

        const double sx = (ndcx * 0.5 + 0.5) * vw;
        const double sy = (1.0 - (ndcy * 0.5 + 0.5)) * vh;

        const Vec3 viewp = view_.transform(world);
        const double span = far - near;
        const double t = (span > 0.0) ? clamp_d(((-viewp.z) - near) / span, 0.0, 1.0) : 0.0;
        return {sx, sy, t, true};
    }

    // 批量投影：out[i] = project(pts[i], vw, vh)。矩阵只构建一次。
    void project_batch(const Vec3* pts, std::size_t n, double vw, double vh,
                       Projected* out) const noexcept {
        if (pts == nullptr || out == nullptr) {
            return;
        }
        ensure();
        for (std::size_t i = 0; i < n; ++i) {
            out[i] = project_ready(pts[i], vw, vh);
        }
    }

private:
    static constexpr double clamp_d(double v, double lo, double hi) noexcept {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    void ensure() const noexcept {
        if (!dirty_) {
            return;
        }
        view_ = Mat4::look_at(eye, target, up);
        proj_ = Mat4::perspective_mutable(fovy_deg * kDeg2Rad, aspect, near, far);
        vp_ = proj_ * view_;
        dirty_ = false;
    }

    // project 的无缓存检查版本（调用方已 ensure）。
    [[nodiscard]] Projected project_ready(const Vec3& world, double vw, double vh) const noexcept {
        const Vec3 clip = vp_.transform(world);
        const double w = vp_.clip_w(world);
        if (w <= 0.0) {
            return {};
        }
        const double invw = 1.0 / w;
        const double ndcx = clip.x * invw;
        const double ndcy = clip.y * invw;
        const double ndcz = clip.z * invw;
        if (ndcz < -1.0 || ndcz > 1.0) {
            return {};
        }
        const double sx = (ndcx * 0.5 + 0.5) * vw;
        const double sy = (1.0 - (ndcy * 0.5 + 0.5)) * vh;
        const Vec3 viewp = view_.transform(world);
        const double span = far - near;
        const double t = (span > 0.0) ? clamp_d(((-viewp.z) - near) / span, 0.0, 1.0) : 0.0;
        return {sx, sy, t, true};
    }

    mutable Mat4 view_{};
    mutable Mat4 proj_{};
    mutable Mat4 vp_{};
    mutable bool dirty_ = true;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CAMERA_HPP
