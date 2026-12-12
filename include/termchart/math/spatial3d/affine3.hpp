// affine3.hpp —— 分离存储的仿射变换 R/t（header-only）
//
// 为什么除了 Mat4 还要这个类型：Mat4 把旋转、平移、缩放混在 16 个数里，
// 做"只改平移、保留旋转"或"只取旋转"时必须先分解。仿射变换把 3×3 旋转与
// 平移分开存，算逆只需转置（旋转正交时），最常用的 3D 变换路径因此不需要
// 通用 4×4 求逆（通用求逆见 matrix/linalg.hpp）。
#ifndef TERMCHART_MATH_SPATIAL3D_AFFINE3_HPP
#define TERMCHART_MATH_SPATIAL3D_AFFINE3_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/quat.hpp"

namespace termchart::math::spatial3d {

struct Affine3 {
    Mat4 linear;          // 只用左上 3×3（旋转/缩放），平移位必须是 0
    Vec3 translation{};   // 平移量

    [[nodiscard]] static constexpr Affine3 identity() noexcept { return {}; }

    [[nodiscard]] static Affine3 from_rotation(const Quat& q) noexcept { return {q.to_mat4(), {}}; }

    [[nodiscard]] static Affine3 from_translation(const Vec3& t) noexcept {
        Affine3 a;
        a.translation = t;
        return a;
    }

    // 从 Mat4 拆出 R/t：平移取第 4 列，线性部分取左上 3×3（缩放会被保留在 linear 里）。
    [[nodiscard]] static Affine3 from_mat4(const Mat4& m) noexcept {
        Affine3 a;
        a.linear = m;
        a.linear.at(0, 3) = a.linear.at(1, 3) = a.linear.at(2, 3) = 0.0;
        a.linear.at(3, 0) = a.linear.at(3, 1) = a.linear.at(3, 2) = 0.0;
        a.linear.at(3, 3) = 1.0;
        a.translation = {m.at(0, 3), m.at(1, 3), m.at(2, 3)};
        return a;
    }

    [[nodiscard]] Mat4 to_mat4() const noexcept {
        Mat4 m = linear;
        m.at(0, 3) = translation.x;
        m.at(1, 3) = translation.y;
        m.at(2, 3) = translation.z;
        m.at(3, 3) = 1.0;
        return m;
    }

    // 作用在点上：R·p + t（含线性部分的缩放）。
    [[nodiscard]] Vec3 apply(const Vec3& p) const noexcept { return linear.transform(p) + translation; }

    // 作用在方向上：只做线性部分，忽略平移。
    [[nodiscard]] Vec3 apply_vector(const Vec3& v) const noexcept { return linear.transform(v); }

    // 组合：this ∘ rhs 表示"先 rhs 再 this"。
    [[nodiscard]] Affine3 operator*(const Affine3& rhs) const noexcept {
        return {linear * rhs.linear, linear.transform(rhs.translation) + translation};
    }

    // 逆：线性部分是纯旋转（正交）时用转置；否则回退到伴随矩阵求逆。
    // 退化（行列式 ≈ 0）时返回单位变换——调用方应先用 determinant() 判可用性。
    [[nodiscard]] Affine3 inverse() const noexcept {
        const double det = determinant();
        if (!(std::fabs(det) > 1e-12)) return {};
        // 3×3 逆 = 伴随矩阵 / det，写回左上角。
        const double a = linear.at(0, 0), b = linear.at(0, 1), c = linear.at(0, 2);
        const double d = linear.at(1, 0), e = linear.at(1, 1), f = linear.at(1, 2);
        const double g = linear.at(2, 0), h = linear.at(2, 1), i = linear.at(2, 2);
        const double inv = 1.0 / det;
        Affine3 r;
        r.linear.at(0, 0) = (e * i - f * h) * inv;
        r.linear.at(0, 1) = (c * h - b * i) * inv;
        r.linear.at(0, 2) = (b * f - c * e) * inv;
        r.linear.at(1, 0) = (f * g - d * i) * inv;
        r.linear.at(1, 1) = (a * i - c * g) * inv;
        r.linear.at(1, 2) = (c * d - a * f) * inv;
        r.linear.at(2, 0) = (d * h - e * g) * inv;
        r.linear.at(2, 1) = (b * g - a * h) * inv;
        r.linear.at(2, 2) = (a * e - b * d) * inv;
        r.translation = r.linear.transform(translation) * -1.0;
        return r;
    }

    [[nodiscard]] double determinant() const noexcept {
        const double a = linear.at(0, 0), b = linear.at(0, 1), c = linear.at(0, 2);
        const double d = linear.at(1, 0), e = linear.at(1, 1), f = linear.at(1, 2);
        const double g = linear.at(2, 0), h = linear.at(2, 1), i = linear.at(2, 2);
        return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    }

    // 纯旋转部分（去掉缩放）：对 3 个列向量做 Gram-Schmidt。
    // 行列式为负（镜像）时第三列取反，保证返回的是真旋转。
    [[nodiscard]] Quat rotation() const noexcept {
        Vec3 c0{linear.at(0, 0), linear.at(1, 0), linear.at(2, 0)};
        Vec3 c1{linear.at(0, 1), linear.at(1, 1), linear.at(2, 1)};
        Vec3 c2{linear.at(0, 2), linear.at(1, 2), linear.at(2, 2)};
        if (!(c0.length() > 1e-12) || !(c1.length() > 1e-12)) return {};
        c0 = c0.normalized();
        c1 = (c1 - c0 * c0.dot(c1)).normalized();
        c2 = cross(c0, c1);
        Mat4 m;
        m.at(0, 0) = c0.x; m.at(0, 1) = c1.x; m.at(0, 2) = c2.x;
        m.at(1, 0) = c0.y; m.at(1, 1) = c1.y; m.at(1, 2) = c2.y;
        m.at(2, 0) = c0.z; m.at(2, 1) = c1.z; m.at(2, 2) = c2.z;
        return Quat::from_mat4(m);
    }

    // 缩放向量（每列模长）；非均匀缩放在 rotation() 里已被丢弃，需要还原就用这里。
    [[nodiscard]] Vec3 scale() const noexcept {
        return {Vec3{linear.at(0, 0), linear.at(1, 0), linear.at(2, 0)}.length(),
                Vec3{linear.at(0, 1), linear.at(1, 1), linear.at(2, 1)}.length(),
                Vec3{linear.at(0, 2), linear.at(1, 2), linear.at(2, 2)}.length()};
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_AFFINE3_HPP
