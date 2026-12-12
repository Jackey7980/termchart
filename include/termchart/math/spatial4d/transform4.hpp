// transform4.hpp —— 5×5 构造与分解：平移 / 6 平面旋转 / 缩放（header-only）
//
// 与 spatial3d/transform.hpp 同一套语义：compose = T·R·S，decompose 逆运算。
// 4D 的旋转部分有 16 个元素，分解时对 4 个列向量做 Gram-Schmidt —— 与 3D 完全
// 同构，只是维数从 3 变 4。
#ifndef TERMCHART_MATH_SPATIAL4D_TRANSFORM4_HPP
#define TERMCHART_MATH_SPATIAL4D_TRANSFORM4_HPP

#include <cmath>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

[[nodiscard]] inline double determinant4(const Mat5& m) noexcept;  // 定义见文件末尾

// 先缩放、再旋转、最后平移（与 3D 的 SRT 语义一致）。
[[nodiscard]] inline Mat5 compose4(const Vec4& translation, const Mat5& rotation, const Vec4& scale) noexcept {
    return translate(translation[0], translation[1], translation[2], translation[3]) * rotation *
           ::termchart::math::spatial4d::scale(scale[0], scale[1], scale[2], scale[3]);
}

struct Decomposed4 {
    Vec4 translation{};
    Mat5 rotation{};
    Vec4 scale{1.0, 1.0, 1.0, 1.0};
    bool mirrored = false;
};

// 假定是"平移 + 旋转 + 正/负缩放"（不含错切）；含错切时返回最接近的 T/R/S。
[[nodiscard]] inline Decomposed4 decompose4(const Mat5& m) noexcept {
    Decomposed4 d;
    d.translation = {m.at(0, 4), m.at(1, 4), m.at(2, 4), m.at(3, 4)};

    Vec4 c[4];
    for (int j = 0; j < 4; ++j) {
        c[j] = {m.at(0, j), m.at(1, j), m.at(2, j), m.at(3, j)};
        d.scale[static_cast<std::size_t>(j)] = c[j].length();
    }
    // 行列式为负 → 有一轴被镜像：把最后一个轴的缩放记负，旋转仍是真正的 SO(4)。
    double det = determinant4(m);
    if (det < 0.0) {
        d.mirrored = true;
        d.scale[3] = -d.scale[3];
        c[3] = c[3] * -1.0;
    }
    // Gram-Schmidt（4 维）：逐个正交化并归一化。
    for (int j = 0; j < 4; ++j) {
        if (!(c[j].length() > 1e-12)) {
            d.rotation = Mat5{};
            return d;
        }
        Vec4 v = c[j];
        for (int k = 0; k < j; ++k) {
            v = v - c[k] * c[k].dot(v);
        }
        const double len = v.length();
        if (!(len > 1e-12)) {
            d.rotation = Mat5{};
            return d;
        }
        c[j] = v * (1.0 / len);
    }
    Mat5 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) r.at(i, j) = c[j][static_cast<std::size_t>(i)];
    }
    d.rotation = r;
    return d;
}

// 左上 4×4 子块的行列式（5×5 齐次矩阵的几何缩放系数就是它）。
[[nodiscard]] inline double determinant4(const Mat5& m) noexcept {
    // 4×4 展开成 4 个 3×3 余子式。
    auto sub3 = [&m](int r0, int r1, int r2, int c0, int c1, int c2) {
        const double a = m.at(r0, c0), b = m.at(r0, c1), c = m.at(r0, c2);
        const double d = m.at(r1, c0), e = m.at(r1, c1), f = m.at(r1, c2);
        const double g = m.at(r2, c0), h = m.at(r2, c1), i = m.at(r2, c2);
        return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    };
    double det = 0.0;
    for (int c = 0; c < 4; ++c) {
        // 按第 0 行展开。
        const int c1 = (c + 1) % 4;
        const int c2 = (c + 2) % 4;
        const int c3 = (c + 3) % 4;
        // 余子式列顺序要保号：按 (c1,c2,c3) 升序时的逆序数决定符号。
        int sorted[3] = {c1, c2, c3};
        int inversions = 0;
        for (int x = 0; x < 3; ++x) {
            for (int y = x + 1; y < 3; ++y) inversions += sorted[x] > sorted[y] ? 1 : 0;
        }
        const double sign = ((c + inversions) % 2 == 0) ? 1.0 : -1.0;
        det += sign * m.at(0, c) * sub3(1, 2, 3, c1, c2, c3);
    }
    return det;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_TRANSFORM4_HPP
