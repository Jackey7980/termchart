// so4.hpp —— SO(4) 的指数/对数映射与双旋转分解（header-only）
//
// 3D 旋转 3 个数就够，4D 要 6 个；且 SO(4) = (S³×S³)/{±1}，任意 4D 旋转都能写成
// **两个平面旋转之积**，两角可以不等。要拿到这两个角/平面并做唯一插值，只能走
// 李代数（反对称矩阵）的 log/exp。
//
// 符号约定与 mat5::rotate_plane 一致：生成元 E_k 的 (i,j) = −1、(j,i) = +1，
// 所以 so4_exp({a,0,0,0,0,0}) == rotate_xy(a)，不会翻号。
#ifndef TERMCHART_MATH_SPATIAL4D_SO4_HPP
#define TERMCHART_MATH_SPATIAL4D_SO4_HPP

#include <array>
#include <cmath>
#include <cstddef>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

// 六个平面的两轴下标，顺序与 rotation4::Plane4 一致。
inline constexpr int kSo4Axis[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};

namespace detail {

// 4×4 行主序：李代数元素不是齐次矩阵，不该借 Mat5。
using M4 = std::array<double, 16>;

inline M4 m4_identity() noexcept {
    M4 r{};
    r[0] = r[5] = r[10] = r[15] = 1.0;
    return r;
}

inline M4 m4_mul(const M4& a, const M4& b) noexcept {
    M4 r{};
    for (int i = 0; i < 4; ++i) {
        for (int k = 0; k < 4; ++k) {
            const double aik = a[static_cast<std::size_t>(i * 4 + k)];
            if (aik == 0.0) continue;
            for (int j = 0; j < 4; ++j) {
                r[static_cast<std::size_t>(i * 4 + j)] += aik * b[static_cast<std::size_t>(k * 4 + j)];
            }
        }
    }
    return r;
}

inline M4 m4_of(const Mat5& m) noexcept {
    M4 r{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) r[static_cast<std::size_t>(i * 4 + j)] = m.at(i, j);
    }
    return r;
}

// 6 个平面分量 → 反对称矩阵（符号见文件头）。
inline M4 m4_skew(const double angles[6]) noexcept {
    M4 a{};
    for (int k = 0; k < 6; ++k) {
        const int i = kSo4Axis[k][0], j = kSo4Axis[k][1];
        a[static_cast<std::size_t>(i * 4 + j)] -= angles[k];
        a[static_cast<std::size_t>(j * 4 + i)] += angles[k];
    }
    return a;
}

// a += angle·(v uᵀ − u vᵀ)：把以 (u,v) 为基的平面旋转累加进反对称矩阵。
inline void m4_add_plane(M4& a, const Vec4& u, const Vec4& v, double angle) noexcept {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            a[static_cast<std::size_t>(i * 4 + j)] +=
                angle * (v[static_cast<std::size_t>(i)] * u[static_cast<std::size_t>(j)] -
                         u[static_cast<std::size_t>(i)] * v[static_cast<std::size_t>(j)]);
        }
    }
}

// 对称 4×4 的 Jacobi 特征分解；输出按 |λ| 升序（只要"最接近零"的子空间）。
inline void sym_eig4(const double in[16], double eval[4], double evec[16]) noexcept {
    double a[4][4] = {};
    double v[4][4] = {};
    for (int i = 0; i < 4; ++i) {
        v[i][i] = 1.0;
        for (int j = 0; j < 4; ++j) a[i][j] = in[static_cast<std::size_t>(i * 4 + j)];
    }
    for (int sweep = 0; sweep < 50; ++sweep) {
        double off = 0.0;
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) off += a[i][j] * a[i][j];
        }
        if (off < 1e-30) break;
        for (int p = 0; p < 3; ++p) {
            for (int q = p + 1; q < 4; ++q) {
                if (!(std::fabs(a[p][q]) > 1e-300)) continue;
                const double th = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
                const double t = ((th >= 0.0) ? 1.0 : -1.0) /
                                 (std::fabs(th) + std::sqrt(th * th + 1.0));
                const double c = 1.0 / std::sqrt(t * t + 1.0);
                const double s = t * c;
                for (int k = 0; k < 4; ++k) {
                    const double akp = a[k][p], akq = a[k][q];
                    a[k][p] = c * akp - s * akq;
                    a[k][q] = s * akp + c * akq;
                }
                for (int k = 0; k < 4; ++k) {
                    const double apk = a[p][k], aqk = a[q][k];
                    a[p][k] = c * apk - s * aqk;
                    a[q][k] = s * apk + c * aqk;
                }
                for (int k = 0; k < 4; ++k) {
                    const double vkp = v[k][p], vkq = v[k][q];
                    v[k][p] = c * vkp - s * vkq;
                    v[k][q] = s * vkp + c * vkq;
                }
            }
        }
    }
    int ord[4] = {0, 1, 2, 3};
    for (int i = 0; i < 4; ++i) {
        for (int j = i + 1; j < 4; ++j) {
            if (std::fabs(a[ord[j]][ord[j]]) < std::fabs(a[ord[i]][ord[i]])) {
                const int t = ord[i];
                ord[i] = ord[j];
                ord[j] = t;
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        eval[i] = a[ord[i]][ord[i]];
        for (int k = 0; k < 4; ++k) evec[static_cast<std::size_t>(k * 4 + i)] = v[k][ord[i]];
    }
}

// 4D 旋转的两个角与两个平面，全部闭式：
//   tr(R)   = 2(c1 + c2)
//   tr(R²)  = 4(c1² + c2²) − 4
// 于是 c1,c2 是 t² − S t + (S²−Q)/2 = 0 的根（S = tr/2、Q = (tr(R²)+4)/4）。
// 平面取 (R+Rᵀ)/2 − c·I 最接近零的特征子空间——在该平面上 R+Rᵀ 恰好等于 2c·I。
// 不用矩阵开方/特征分解：那两条路在等角旋转（两角相等）上都会退化。
struct So4Invariants {
    double angle[2] = {0.0, 0.0};
    Vec4 basis[2][2] = {};
    bool ok = false;
};

inline So4Invariants so4_invariants(const Mat5& r) noexcept {
    So4Invariants out;
    const M4 rot = m4_of(r);

    double tr = 0.0, tr2 = 0.0;
    for (int i = 0; i < 4; ++i) tr += rot[static_cast<std::size_t>(i * 4 + i)];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            tr2 += rot[static_cast<std::size_t>(i * 4 + j)] * rot[static_cast<std::size_t>(j * 4 + i)];
        }
    }
    const double s = 0.5 * tr;
    const double q = 0.25 * (tr2 + 4.0);
    double disc = 2.0 * q - s * s;  // (c1 − c2)²
    if (disc < 0.0) {
        if (disc < -1e-9) return out;  // 不是旋转矩阵
        disc = 0.0;
    }
    const double root = std::sqrt(disc);
    double cs[2] = {0.5 * (s + root), 0.5 * (s - root)};
    for (double& c : cs) c = std::fmin(1.0, std::fmax(-1.0, c));
    out.angle[0] = std::acos(cs[0]);
    out.angle[1] = std::acos(cs[1]);

    double sym[16] = {};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            sym[static_cast<std::size_t>(i * 4 + j)] =
                0.5 * (rot[static_cast<std::size_t>(i * 4 + j)] + rot[static_cast<std::size_t>(j * 4 + i)]);
        }
    }

    double eval[4] = {};
    double evec[16] = {};
    for (int p = 0; p < 2; ++p) {
        double m[16];
        for (int i = 0; i < 16; ++i) m[i] = sym[i];
        for (int i = 0; i < 4; ++i) m[static_cast<std::size_t>(i * 4 + i)] -= cs[p];
        sym_eig4(m, eval, evec);
        // 等角旋转时两个平面简并（四个特征值都≈0），第二个平面错开取后两个向量。
        const bool flat = (std::fabs(eval[0]) < 1e-9 && std::fabs(eval[1]) < 1e-9 &&
                           std::fabs(eval[2]) < 1e-9 && std::fabs(eval[3]) < 1e-9);
        const int first = (flat && p == 1) ? 2 : 0;
        for (int b = 0; b < 2; ++b) {
            Vec4 v{};
            for (int k = 0; k < 4; ++k) v[static_cast<std::size_t>(k)] = evec[static_cast<std::size_t>(k * 4 + first + b)];
            out.basis[p][b] = v;
        }
        // 用 R 的作用重定第二基方向：R u = c·u + sinθ·v。
        Vec4 ru{};
        for (int i = 0; i < 4; ++i) {
            double acc = 0.0;
            for (int j = 0; j < 4; ++j) {
                acc += rot[static_cast<std::size_t>(i * 4 + j)] * out.basis[p][0][static_cast<std::size_t>(j)];
            }
            ru[static_cast<std::size_t>(i)] = acc;
        }
        Vec4 w{};
        for (int i = 0; i < 4; ++i) {
            w[static_cast<std::size_t>(i)] = ru[static_cast<std::size_t>(i)] - cs[p] * out.basis[p][0][static_cast<std::size_t>(i)];
        }
        const double len = w.length();
        if (len > 1e-9) out.basis[p][1] = w * (1.0 / len);
    }
    out.ok = true;
    return out;
}

}  // namespace detail

// 指数映射：6 个平面角 → 旋转矩阵。
// 缩放-平方：先把 ‖A‖ 压到 0.5 以下（14 项 Taylor 已远超双精度），平方 k 次还原。
[[nodiscard]] inline Mat5 so4_exp(const double angles[6]) noexcept {
    detail::M4 a = detail::m4_skew(angles);
    double nrm = 0.0;
    for (double v : a) nrm += v * v;
    nrm = std::sqrt(nrm);

    int squarings = 0;
    while (squarings < 60 && std::ldexp(nrm, -squarings) > 0.5) ++squarings;
    const double factor = std::ldexp(1.0, -squarings);
    for (double& v : a) v *= factor;

    detail::M4 term = detail::m4_identity();
    detail::M4 sum = detail::m4_identity();
    for (int n = 1; n <= 14; ++n) {
        term = detail::m4_mul(term, a);
        const double inv_n = 1.0 / static_cast<double>(n);
        for (double& v : term) v *= inv_n;
        for (std::size_t i = 0; i < 16; ++i) sum[i] += term[i];
    }
    for (int k = 0; k < squarings; ++k) sum = detail::m4_mul(sum, sum);

    Mat5 out;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) out.at(i, j) = sum[static_cast<std::size_t>(i * 4 + j)];
    }
    return out;
}

// 对数映射：旋转矩阵 → 6 个平面角。非旋转（含镜像）返回 false 且不写 out。
[[nodiscard]] inline bool so4_log(const Mat5& r, double out_angles[6]) noexcept {
    const detail::So4Invariants inv = detail::so4_invariants(r);
    if (!inv.ok) return false;

    detail::M4 a{};
    for (int p = 0; p < 2; ++p) {
        if (inv.angle[p] < 1e-12) continue;
        detail::m4_add_plane(a, inv.basis[p][0], inv.basis[p][1], inv.angle[p]);
    }
    for (int k = 0; k < 6; ++k) {
        const int i = kSo4Axis[k][0], j = kSo4Axis[k][1];
        out_angles[k] = a[static_cast<std::size_t>(j * 4 + i)];  // 与 m4_skew 互逆
    }
    return true;
}

// 双旋转分解：两个角 + 两组平面基（basis[p][0..1] 张成第 p 个不变平面）。
struct DoubleRotation {
    double angle[2] = {0.0, 0.0};
    Vec4 basis[2][2] = {};
    bool ok = false;
};

[[nodiscard]] inline DoubleRotation so4_decompose(const Mat5& r) noexcept {
    const detail::So4Invariants inv = detail::so4_invariants(r);
    DoubleRotation out;
    if (!inv.ok) return out;
    out.angle[0] = inv.angle[0];
    out.angle[1] = inv.angle[1];
    out.basis[0][0] = inv.basis[0][0];
    out.basis[0][1] = inv.basis[0][1];
    out.basis[1][0] = inv.basis[1][0];
    out.basis[1][1] = inv.basis[1][1];
    out.ok = true;
    return out;
}

// 旋转矩阵的逆 = 左上 4×4 的转置。
[[nodiscard]] inline Mat5 so4_transpose(const Mat5& m) noexcept {
    Mat5 out;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) out.at(i, j) = m.at(j, i);
    }
    return out;
}

// 4D 旋转插值：唯一正确的做法是走李代数——直接对矩阵元素 lerp 结果不再是旋转。
[[nodiscard]] inline Mat5 so4_slerp(const Mat5& a, const Mat5& b, double t) noexcept {
    double ang[6] = {};
    if (!so4_log(so4_transpose(a) * b, ang)) return (t < 0.5) ? a : b;
    for (int k = 0; k < 6; ++k) ang[k] *= t;
    return a * so4_exp(ang);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_SO4_HPP
