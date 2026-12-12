// mat4.hpp —— 4×4 齐次变换矩阵（header-only，行主序）
//
// 约定与图形教材一致：矩阵 × 列向量，元素 m[r*4+c] 即第 r 行第 c 列。
// 变换链 = perspective · look_at，即 clip = perspective(look_at(p))。
//
// 与 matrix/mat4.hpp 的分工：那边是纯代数（Matrix<4,4>、乘逆、谱分解），
// 不认"相机/投影"语义；本头是**3D 变换语义**（view/projection/TRS），
// 并且投影矩阵支持随时改（resize 后改 fovy/aspect 的移动端惯用法）。
#ifndef TERMCHART_MATH_SPATIAL3D_MAT4_HPP
#define TERMCHART_MATH_SPATIAL3D_MAT4_HPP

#include <cmath>

#include "termchart/math/vec/vec3.hpp"
#include "termchart/math/vec/vec4.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;
using Vec4 = vec::Vec4;

struct Mat4 {
    double m[16] = {};  // 行主序，初值全 0

    constexpr Mat4() { identity(); }

    constexpr void identity() noexcept {
        for (int i = 0; i < 16; ++i) {
            m[i] = (i % 5 == 0) ? 1.0 : 0.0;  // 对角线（index 0,5,10,15）
        }
    }

    constexpr double& at(int r, int c) noexcept { return m[r * 4 + c]; }
    constexpr double at(int r, int c) const noexcept { return m[r * 4 + c]; }

    // M · (x,y,z,1)，丢弃齐次分量（需要 w 时用 transform_vec4 / clip_w）。
    constexpr Vec3 transform(const Vec3& p) const noexcept {
        const double x = p.x, y = p.y, z = p.z;
        return {m[0] * x + m[1] * y + m[2] * z + m[3],
                m[4] * x + m[5] * y + m[6] * z + m[7],
                m[8] * x + m[9] * y + m[10] * z + m[11]};
    }

    // 完整齐次结果 M · (x,y,z,1)：透视投影后需要它做裁剪（-w ≤ x,y,z ≤ w）。
    constexpr Vec4 transform_vec4(const Vec3& p) const noexcept {
        const double x = p.x, y = p.y, z = p.z;
        return {m[0] * x + m[1] * y + m[2] * z + m[3],
                m[4] * x + m[5] * y + m[6] * z + m[7],
                m[8] * x + m[9] * y + m[10] * z + m[11],
                m[12] * x + m[13] * y + m[14] * z + m[15]};
    }

    // 透视除法后的齐次 w（投影矩阵填在 m[11]，clip.w = -z_view）。
    constexpr double clip_w(const Vec3& p) const noexcept {
        const double x = p.x, y = p.y, z = p.z;
        return m[12] * x + m[13] * y + m[14] * z + m[15];
    }

    // ---- 成员式构造（新代码推荐；自由函数保留给既有调用方） ----

    [[nodiscard]] static constexpr Mat4 translate(double tx, double ty, double tz) noexcept {
        Mat4 r;
        r.at(0, 3) = tx;
        r.at(1, 3) = ty;
        r.at(2, 3) = tz;
        return r;
    }

    [[nodiscard]] static constexpr Mat4 scale(double sx, double sy, double sz) noexcept {
        Mat4 r;
        r.at(0, 0) = sx;
        r.at(1, 1) = sy;
        r.at(2, 2) = sz;
        return r;
    }

    // 绕任意单位轴旋转（Rodrigues）；axis 非单位时按长度归一，零轴返回单位矩阵。
    [[nodiscard]] static inline Mat4 rotate_axis(const Vec3& axis, double angle_rad) noexcept {
        const double len = axis.length();
        if (!(len > 0.0)) {
            return {};
        }
        const double x = axis.x / len, y = axis.y / len, z = axis.z / len;
        const double c = std::cos(angle_rad), s = std::sin(angle_rad);
        const double t = 1.0 - c;
        Mat4 r;
        r.at(0, 0) = t * x * x + c;
        r.at(0, 1) = t * x * y - s * z;
        r.at(0, 2) = t * x * z + s * y;
        r.at(1, 0) = t * x * y + s * z;
        r.at(1, 1) = t * y * y + c;
        r.at(1, 2) = t * y * z - s * x;
        r.at(2, 0) = t * x * z - s * y;
        r.at(2, 1) = t * y * z + s * x;
        r.at(2, 2) = t * z * z + c;
        return r;
    }

    // 透视投影（右手系，相机看向 -Z）。**可随时改**：改 fovy/aspect 不必重建对象。
    static inline Mat4 perspective_mutable(double fovy_rad, double aspect, double near,
                                           double far) noexcept {
        Mat4 r;  // 全 0
        const double f = 1.0 / std::tan(fovy_rad / 2.0);
        r.at(0, 0) = f / aspect;
        r.at(1, 1) = f;
        r.at(2, 2) = (far + near) / (near - far);
        r.at(2, 3) = (2.0 * far * near) / (near - far);
        r.at(3, 2) = -1.0;
        return r;
    }

    // 正交投影（left/right/bottom/top/near/far 同坐标系）。
    [[nodiscard]] static constexpr Mat4 ortho(double l, double r, double b, double t, double n,
                                             double f) noexcept {
        Mat4 m;
        m.at(0, 0) = 2.0 / (r - l);
        m.at(1, 1) = 2.0 / (t - b);
        m.at(2, 2) = -2.0 / (f - n);
        m.at(0, 3) = -(r + l) / (r - l);
        m.at(1, 3) = -(t + b) / (t - b);
        m.at(2, 3) = -(f + n) / (f - n);
        return m;
    }

    // 视图矩阵：世界 → 以 eye 为原点、看向 center 的相机空间。
    // up 与视线近似平行时退化为 (0,0,1)，避免叉乘退化出零向量。
    [[nodiscard]] static inline Mat4 look_at(const Vec3& eye, const Vec3& center,
                                             const Vec3& up) noexcept {
        const Vec3 z = (eye - center).normalized();
        Vec3 up_used = up;
        if (std::fabs(z.dot(up_used)) > 0.999) {
            up_used = Vec3{0.0, 0.0, 1.0};
        }
        const Vec3 x = cross(up_used, z).normalized();
        const Vec3 y = cross(z, x);
        Mat4 r;
        r.at(0, 0) = x.x;
        r.at(0, 1) = x.y;
        r.at(0, 2) = x.z;
        r.at(0, 3) = -x.dot(eye);
        r.at(1, 0) = y.x;
        r.at(1, 1) = y.y;
        r.at(1, 2) = y.z;
        r.at(1, 3) = -y.dot(eye);
        r.at(2, 0) = z.x;
        r.at(2, 1) = z.y;
        r.at(2, 2) = z.z;
        r.at(2, 3) = -z.dot(eye);
        r.at(3, 3) = 1.0;
        return r;
    }
};

constexpr Mat4 operator*(const Mat4& a, const Mat4& b) noexcept {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double s = 0.0;
            for (int k = 0; k < 4; ++k) {
                s += a.at(i, k) * b.at(k, j);
            }
            r.at(i, j) = s;
        }
    }
    return r;
}

// ---- 自由函数：与既有调用方（chart/spatial3d、tests）逐字节兼容 ----

constexpr Mat4 translate(double tx, double ty, double tz) noexcept {
    return Mat4::translate(tx, ty, tz);
}

constexpr Mat4 scale(double sx, double sy, double sz) noexcept {
    return Mat4::scale(sx, sy, sz);
}

// 绕 X 轴旋转（右手系，正角逆时针看向 +X）。
constexpr Mat4 rotate_x(double a) noexcept {
    Mat4 r;
    const double c = std::cos(a), s = std::sin(a);
    r.at(1, 1) = c;
    r.at(1, 2) = -s;
    r.at(2, 1) = s;
    r.at(2, 2) = c;
    return r;
}

constexpr Mat4 rotate_y(double a) noexcept {
    Mat4 r;
    const double c = std::cos(a), s = std::sin(a);
    r.at(0, 0) = c;
    r.at(0, 2) = s;
    r.at(2, 0) = -s;
    r.at(2, 2) = c;
    return r;
}

constexpr Mat4 rotate_z(double a) noexcept {
    Mat4 r;
    const double c = std::cos(a), s = std::sin(a);
    r.at(0, 0) = c;
    r.at(0, 1) = -s;
    r.at(1, 0) = s;
    r.at(1, 1) = c;
    return r;
}

// 透视投影（右手系，相机看向 -Z）。fovy/near/far 单位为同一坐标空间。
inline Mat4 perspective(double fovy_rad, double aspect, double near, double far) noexcept {
    return Mat4::perspective_mutable(fovy_rad, aspect, near, far);
}

// 视图矩阵：把世界坐标变换到以 eye 为原点、看向 center 的相机空间。
inline Mat4 look_at(const Vec3& eye, const Vec3& center, const Vec3& up) noexcept {
    return Mat4::look_at(eye, center, up);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MAT4_HPP
