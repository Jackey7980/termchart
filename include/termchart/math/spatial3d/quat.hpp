// quat.hpp —— 单位四元数：旋转表示、插值、与 Mat4 互转（header-only）
//
// 为什么内部表示用四元数而不是欧拉角：多层变换叠加（相机轨道 + 物体自转 +
// 4D 旋转平面投影）时欧拉角会万向节死锁，而且线性插值走的是错误路径。
// 欧拉角只出现在"用户输入 / 显示"两端，进出各转一次（见 euler.hpp）。
//
// 约定：本类型的四元数用于表示**旋转**，非单位四元数在参与组合前先归一化；
// 归一化遇到零长度时退化为单位四元数（不抛异常、不产生 NaN）。
#ifndef TERMCHART_MATH_SPATIAL3D_QUAT_HPP
#define TERMCHART_MATH_SPATIAL3D_QUAT_HPP

#include <cmath>
#include <cstddef>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

struct Quat {
    double w = 1.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    [[nodiscard]] static constexpr Quat identity() noexcept { return {}; }

    // 轴角构造：axis 不必归一化；轴长为 0 时返回单位四元数（宁可不转，也不给 NaN）。
    [[nodiscard]] static Quat from_axis_angle(const Vec3& axis, double radians) noexcept {
        const double len = axis.length();
        if (!(len > 0.0)) return {};
        const double half = 0.5 * radians;
        const double s = std::sin(half) / len;
        return {std::cos(half), axis.x * s, axis.y * s, axis.z * s};
    }

    // 从 Mat4 左上 3×3 取旋转部分（其余分量忽略）。用于反解相机/对象的朝向。
    [[nodiscard]] static Quat from_mat4(const Mat4& m) noexcept {
        const double m00 = m.at(0, 0), m01 = m.at(0, 1), m02 = m.at(0, 2);
        const double m10 = m.at(1, 0), m11 = m.at(1, 1), m12 = m.at(1, 2);
        const double m20 = m.at(2, 0), m21 = m.at(2, 1), m22 = m.at(2, 2);
        const double trace = m00 + m11 + m22;
        Quat q;
        if (trace > 0.0) {
            const double s = std::sqrt(trace + 1.0) * 2.0;  // 4w
            q = {0.25 * s, (m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s};
        } else if (m00 > m11 && m00 > m22) {
            const double s = std::sqrt(1.0 + m00 - m11 - m22) * 2.0;  // 4x
            q = {(m21 - m12) / s, 0.25 * s, (m01 + m10) / s, (m02 + m20) / s};
        } else if (m11 > m22) {
            const double s = std::sqrt(1.0 + m11 - m00 - m22) * 2.0;  // 4y
            q = {(m02 - m20) / s, (m01 + m10) / s, 0.25 * s, (m12 + m21) / s};
        } else {
            const double s = std::sqrt(1.0 + m22 - m00 - m11) * 2.0;  // 4z
            q = {(m10 - m01) / s, (m02 + m20) / s, (m12 + m21) / s, 0.25 * s};
        }
        return q.normalized();
    }

    [[nodiscard]] double norm() const noexcept {
        return std::sqrt(w * w + x * x + y * y + z * z);
    }

    [[nodiscard]] Quat normalized() const noexcept {
        const double n = norm();
        if (!(n > 0.0)) return {};
        const double inv = 1.0 / n;
        return {w * inv, x * inv, y * inv, z * inv};
    }

    [[nodiscard]] constexpr Quat conjugate() const noexcept { return {w, -x, -y, -z}; }

    // 单位四元数的逆是共轭；这里先归一化，非单位输入也给出正确结果。
    [[nodiscard]] Quat inverse() const noexcept { return normalized().conjugate(); }

    // Hamilton 积：this ∘ rhs 表示"先 rhs 再 this"（与矩阵乘法同序）。
    [[nodiscard]] constexpr Quat operator*(const Quat& rhs) const noexcept {
        return {w * rhs.w - x * rhs.x - y * rhs.y - z * rhs.z,
                w * rhs.x + x * rhs.w + y * rhs.z - z * rhs.y,
                w * rhs.y - x * rhs.z + y * rhs.w + z * rhs.x,
                w * rhs.z + x * rhs.y - y * rhs.x + z * rhs.w};
    }

    [[nodiscard]] constexpr Quat operator*(double s) const noexcept { return {w * s, x * s, y * s, z * s}; }
    [[nodiscard]] constexpr Quat operator+(const Quat& o) const noexcept {
        return {w + o.w, x + o.x, y + o.y, z + o.z};
    }
    [[nodiscard]] constexpr Quat operator-(const Quat& o) const noexcept {
        return {w - o.w, x - o.x, y - o.y, z - o.z};
    }
    [[nodiscard]] constexpr Quat operator-() const noexcept { return {-w, -x, -y, -z}; }

    [[nodiscard]] constexpr double dot(const Quat& o) const noexcept {
        return w * o.w + x * o.x + y * o.y + z * o.z;
    }

    // 旋转向量：v' = q v q*（展开成无四元数乘法的形式，省一次构造）。
    [[nodiscard]] Vec3 rotate(const Vec3& v) const noexcept {
        const double tx = 2.0 * (y * v.z - z * v.y);
        const double ty = 2.0 * (z * v.x - x * v.z);
        const double tz = 2.0 * (x * v.y - y * v.x);
        return {v.x + w * tx + (y * tz - z * ty),
                v.y + w * ty + (z * tx - x * tz),
                v.z + w * tz + (x * ty - y * tx)};
    }

    // 转 4×4 旋转矩阵（平移/缩放位保持单位阵，可直接乘进变换栈）。
    [[nodiscard]] Mat4 to_mat4() const noexcept {
        const Quat q = normalized();
        Mat4 r;
        const double xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
        const double xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
        const double wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
        const double r00 = 1.0 - 2.0 * (yy + zz);
        const double r01 = 2.0 * (xy - wz);
        const double r02 = 2.0 * (xz + wy);
        const double r10 = 2.0 * (xy + wz);
        const double r11 = 1.0 - 2.0 * (xx + zz);
        const double r12 = 2.0 * (yz - wx);
        const double r20 = 2.0 * (xz - wy);
        const double r21 = 2.0 * (yz + wx);
        const double r22 = 1.0 - 2.0 * (xx + yy);
        r.at(0, 0) = r00; r.at(0, 1) = r01; r.at(0, 2) = r02;
        r.at(1, 0) = r10; r.at(1, 1) = r11; r.at(1, 2) = r12;
        r.at(2, 0) = r20; r.at(2, 1) = r21; r.at(2, 2) = r22;
        return r;
    }

    // 轴角读出：旋转量 ∈ [0, π]（四元数符号二义性在 w<0 时翻正）。
    [[nodiscard]] double angle() const noexcept {
        const Quat q = w < 0.0 ? -(*this) : *this;
        return 2.0 * std::acos(std::fmin(1.0, std::fmax(-1.0, q.normalized().w)));
    }

    [[nodiscard]] Vec3 axis() const noexcept {
        const Quat q = w < 0.0 ? -(*this) : *this;
        const double s = std::sqrt(std::fmax(0.0, 1.0 - q.w * q.w));
        if (!(s > 1e-12)) return {0.0, 0.0, 1.0};
        return {q.x / s, q.y / s, q.z / s};
    }

    // 球面线性插值。四点注意：(1) 取短弧（dot<0 时翻号）；(2) 近平行时退到 nlerp，
    // 避免 sin(θ)→0 的除零；(3) t 不受限，可做外插；(4) 结果总是单位四元数。
    [[nodiscard]] static Quat slerp(const Quat& a, const Quat& b, double t) noexcept {
        const Quat qa = a.normalized();
        Quat qb = b.normalized();
        double d = qa.dot(qb);
        if (d < 0.0) {
            qb = -qb;
            d = -d;
        }
        if (d > 0.9995) {
            return (qa + (qb - qa) * t).normalized();
        }
        const double theta = std::acos(std::fmin(1.0, d));
        const double sin_theta = std::sin(theta);
        const double wa = std::sin((1.0 - t) * theta) / sin_theta;
        const double wb = std::sin(t * theta) / sin_theta;
        return (qa * wa + qb * wb).normalized();
    }

    [[nodiscard]] static constexpr bool nearly_equal(const Quat& a, const Quat& b,
                                                     double eps = 1e-9) noexcept {
        // q 与 -q 表示同一旋转，比较时两种符号都接受。
        const bool same = std::fabs(a.w - b.w) <= eps && std::fabs(a.x - b.x) <= eps &&
                          std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
        const bool flipped = std::fabs(a.w + b.w) <= eps && std::fabs(a.x + b.x) <= eps &&
                             std::fabs(a.y + b.y) <= eps && std::fabs(a.z + b.z) <= eps;
        return same || flipped;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_QUAT_HPP
