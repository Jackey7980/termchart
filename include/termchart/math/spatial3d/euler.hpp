// euler.hpp —— 欧拉角 <-> 四元数/矩阵（header-only）
//
// 欧拉角只用于**用户输入与显示**（拖动条、DSL 配置、日志），不参与内部组合：
// 组合走四元数（quat.hpp），因此这里只提供两个方向的转换。
//
// 旋转顺序按右手系语义定义：`EulerOrder::XYZ` 表示"先绕 X、再绕 Y、最后绕 Z"，
// 与 `R = Rz · Ry · Rx` 等价。**角度 -> 四元数**六种顺序都支持（终端图表 3D 视角
// 只需要 YXZ，其余顺序留给导入外部模型的场景）；**四元数 -> 角度**只有 XYZ / YXZ /
// ZYX 有解析解，其余三种退回 XYZ 分解并把 `Euler::order` 改成 XYZ（见 to_euler）。
#ifndef TERMCHART_MATH_SPATIAL3D_EULER_HPP
#define TERMCHART_MATH_SPATIAL3D_EULER_HPP

#include <cmath>
#include <cstddef>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/quat.hpp"

namespace termchart::math::spatial3d {

enum class EulerOrder {
    XYZ,  // R = Rz·Ry·Rx
    XZY,  // R = Ry·Rz·Rx
    YXZ,  // R = Rz·Rx·Ry（相机常用：先偏航、再俯仰、最后翻滚）
    YZX,
    ZXY,
    ZYX,
};

struct Euler {
    double x = 0.0;  // 绕 X（弧度）
    double y = 0.0;  // 绕 Y
    double z = 0.0;  // 绕 Z
    EulerOrder order = EulerOrder::YXZ;

    [[nodiscard]] static constexpr Euler degrees(double xd, double yd, double zd,
                                                 EulerOrder order_ = EulerOrder::YXZ) noexcept {
        return {xd * 0.017453292519943295769, yd * 0.017453292519943295769,
                zd * 0.017453292519943295769, order_};
    }
};

namespace detail {

[[nodiscard]] inline Quat axis_quat(double angle, int axis) noexcept {
    if (!(angle != 0.0)) return {};
    Vec3 a{0.0, 0.0, 0.0};
    a[static_cast<std::size_t>(axis)] = 1.0;
    return Quat::from_axis_angle(a, angle);
}

}  // namespace detail

// 欧拉角 -> 四元数。顺序由 order 决定"谁先作用"。
[[nodiscard]] inline Quat to_quat(const Euler& e) noexcept {
    const Quat qx = detail::axis_quat(e.x, 0);
    const Quat qy = detail::axis_quat(e.y, 1);
    const Quat qz = detail::axis_quat(e.z, 2);
    switch (e.order) {
        case EulerOrder::XYZ: return qz * qy * qx;
        case EulerOrder::XZY: return qy * qz * qx;
        case EulerOrder::YXZ: return qz * qx * qy;
        case EulerOrder::YZX: return qx * qz * qy;
        case EulerOrder::ZXY: return qy * qx * qz;
        case EulerOrder::ZYX: return qx * qy * qz;
    }
    return qz * qx * qy;
}

[[nodiscard]] inline Mat4 to_mat4(const Euler& e) noexcept { return to_quat(e).to_mat4(); }

// 四元数 -> 欧拉角。只有 XYZ / YXZ / ZYX 有解析解（图表视角只需要这三种；
// 其余顺序见下面的 default 分支）。中间那个角落在 (-π/2, π/2] 主区间内；
// 万向节附近（|sin(中间角)| 接近 1）两个外侧角不可分离，此时把组合量全部
// 记在"先作用"的那个角上、另一个置 0，保证往返转换稳定而不是随机挑一组解。
[[nodiscard]] inline Euler to_euler(const Quat& q_in, EulerOrder order = EulerOrder::YXZ) noexcept {
    const Quat q = q_in.normalized();
    const double w = q.w, x = q.x, y = q.y, z = q.z;
    Euler e;
    e.order = order;
    switch (order) {
        case EulerOrder::YXZ: {
            // R = Rz·Rx·Ry：中间角是绕 X 的俯仰，R[2][1] = sin(pitch)。
            const double sinp = 2.0 * (w * x + y * z);
            e.x = std::asin(std::fmin(1.0, std::fmax(-1.0, sinp)));
            if (std::fabs(sinp) > 0.999999) {
                // 俯仰卡在 ±90°：yaw 与 roll 只以 (yaw ± roll) 的组合出现，
                // 把组合量记在 yaw 上、roll 置 0（R[0][0]/R[0][2] 在 z=0 时即 cos/sin）。
                const double m02 = 2.0 * (x * z + w * y);
                const double m00 = 1.0 - 2.0 * (y * y + z * z);
                e.y = std::atan2(m02, m00);
                e.z = 0.0;
            } else {
                e.y = std::atan2(-2.0 * (x * z - w * y), 1.0 - 2.0 * (x * x + y * y));
                e.z = std::atan2(-2.0 * (x * y - w * z), 1.0 - 2.0 * (x * x + z * z));
            }
            return e;
        }
        case EulerOrder::XYZ: {
            const double siny = 2.0 * (w * y - z * x);
            e.y = std::asin(std::fmin(1.0, std::fmax(-1.0, siny)));
            if (std::fabs(siny) > 0.999999) {
                e.x = 2.0 * std::atan2(x, w);
                e.z = 0.0;
            } else {
                e.x = std::atan2(2.0 * (w * x + y * z), 1.0 - 2.0 * (x * x + y * y));
                e.z = std::atan2(2.0 * (w * z + x * y), 1.0 - 2.0 * (y * y + z * z));
            }
            return e;
        }
        case EulerOrder::ZYX: {
            // R = Rx·Ry·Rz：中间角是绕 Y 的俯仰，R[0][2] = sin(pitch)。
            const double siny = 2.0 * (w * y + x * z);
            e.y = std::asin(std::fmin(1.0, std::fmax(-1.0, siny)));
            if (std::fabs(siny) > 0.999999) {
                // 俯仰卡在 ±90°：yaw 与 roll 只以 (roll ± yaw) 的组合出现，
                // 把组合量记在 yaw(z) 上、roll(x) 置 0。
                const double m21 = 2.0 * (y * z + w * x);  // R[2][1]
                const double m20 = 2.0 * (x * z - w * y);  // R[2][0]
                e.z = siny >= 0.0 ? std::atan2(m21, -m20) : std::atan2(-m21, m20);
                e.x = 0.0;
            } else {
                // roll(x) 看 -R[1][2]/R[2][2]，yaw(z) 看 -R[0][1]/R[0][0]。
                e.x = std::atan2(2.0 * (w * x - y * z), 1.0 - 2.0 * (x * x + y * y));
                e.z = std::atan2(2.0 * (w * z - x * y), 1.0 - 2.0 * (y * y + z * z));
            }
            return e;
        }
        default:
            // XZY / YZX / ZXY 没有便宜的解析式。**不**返回"套着错误 order 标签的
            // XYZ 角度"（那样 to_quat 会给出另一个旋转）；这里直接退回 XYZ 分解，
            // 并把 order 一起改写成 XYZ，保证 to_quat(to_euler(q, o)) 仍等于 q。
            // 需要精确的其余顺序请用 to_mat4() + 自己的分解逻辑。
            return to_euler(q, EulerOrder::XYZ);
    }
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_EULER_HPP
