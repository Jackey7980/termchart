// math/numeric/ransac.hpp —— 直线 / 圆 / 平面 / 球的确定性 RANSAC（header-only）
//
// 为什么不用 std::mt19937 + std::uniform_*：标准库的分布实现是"实现定义"的，
// 同一 seed 在 MinGW / libc++ / MSVC 上抽样序列不同 → 拟合结果不逐字节一致，
// golden 与跨平台回归立刻失效。这里用 xorshift32 + 整数取模，自己定义序列（8.5 / 8.6）。
//
// 流程固定为三段：最小样本假设 → 内点计数 → 用全部内点做最小二乘精修。
// 精修比"取最好的假设"重要：RANSAC 只负责挑出内点集合。
#ifndef TERMCHART_MATH_NUMERIC_RANSAC_HPP
#define TERMCHART_MATH_NUMERIC_RANSAC_HPP

#include "termchart/math/matrix/matrix_solve.hpp"
#include "termchart/math/numeric/pca.hpp"
#include "termchart/math/vec/vec2.hpp"
#include "termchart/math/vec/vec3.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace termchart::math::numeric {

// 确定性伪随机：xorshift32。seed == 0 会被替换成 1（全零状态不动）。
class Xorshift32 {
public:
    explicit constexpr Xorshift32(std::uint32_t seed = 0x9e3779b9u)
        : state_(seed == 0u ? 1u : seed) {}

    [[nodiscard]] constexpr std::uint32_t next() noexcept {
        std::uint32_t x = state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state_ = x;
        return x;
    }

    [[nodiscard]] constexpr double next_unit() noexcept {
        return static_cast<double>(next() >> 8) * (1.0 / 16777216.0);
    }

    [[nodiscard]] constexpr std::size_t index(std::size_t n) noexcept {
        return n == 0 ? 0 : static_cast<std::size_t>(next() % static_cast<std::uint32_t>(n));
    }

private:
    std::uint32_t state_;
};

// 从 n 个下标里抽 k 个互不相同的（k 很小、n 一般也不大，用线性查重即可）。
inline bool sample_indices(Xorshift32& rng, std::size_t n, std::size_t k,
                           std::vector<std::size_t>& out) {
    if (k > n) return false;
    out.clear();
    while (out.size() < k) {
        const std::size_t candidate = rng.index(n);
        bool duplicate = false;
        for (const std::size_t v : out) {
            if (v == candidate) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) out.push_back(candidate);
    }
    return true;
}

struct Line2Model {
    vec::Vec2 point{};
    vec::Vec2 direction{1.0, 0.0};
    double rms = 0.0;
    std::size_t inliers = 0;
    bool ok = false;
};

struct Circle2Model {
    vec::Vec2 center{};
    double radius = 0.0;
    double rms = 0.0;
    std::size_t inliers = 0;
    bool ok = false;
};

struct PlaneModel3 {
    vec::Vec3 normal{0.0, 0.0, 1.0};
    double offset = 0.0;
    double rms = 0.0;
    std::size_t inliers = 0;
    bool ok = false;
};

struct SphereModel {
    vec::Vec3 center{};
    double radius = 0.0;
    double rms = 0.0;
    std::size_t inliers = 0;
    bool ok = false;
};

namespace detail {

inline double point_line_distance(const vec::Vec2& p, const vec::Vec2& a, const vec::Vec2& dir) {
    const double len = dir.length();
    if (!(len > 1e-300)) return 1e300;
    const vec::Vec2 d = p - a;
    return std::abs(dir.x * d.y - dir.y * d.x) / len;
}

// 三点外接圆；共线返回 false。
inline bool circumcircle(const vec::Vec2& a, const vec::Vec2& b, const vec::Vec2& c,
                         vec::Vec2& center, double& radius) {
    const double d = 2.0 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
    if (std::abs(d) < 1e-12) return false;
    const double aa = a.x * a.x + a.y * a.y;
    const double bb = b.x * b.x + b.y * b.y;
    const double cc = c.x * c.x + c.y * c.y;
    center.x = (aa * (b.y - c.y) + bb * (c.y - a.y) + cc * (a.y - b.y)) / d;
    center.y = (aa * (c.x - b.x) + bb * (a.x - c.x) + cc * (b.x - a.x)) / d;
    radius = (a - center).length();
    return radius > 0.0;
}

inline double point_plane_distance(const vec::Vec3& p, const vec::Vec3& normal, double offset) {
    return std::abs(normal.dot(p) - offset);
}

}  // namespace detail

// 直线拟合：距离阈值 threshold，迭代 iterations 次，seed 决定抽样序列。
[[nodiscard]] inline Line2Model fit_line_2d(std::span<const vec::Vec2> points, double threshold,
                                            int iterations = 300,
                                            std::uint32_t seed = 0x9e3779b9u) {
    Line2Model out;
    if (points.size() < 3 || !(threshold > 0.0)) return out;

    Xorshift32 rng(seed);
    std::vector<std::size_t> pick;
    std::vector<vec::Vec2> best_inliers;
    for (int it = 0; it < iterations; ++it) {
        if (!sample_indices(rng, points.size(), 2, pick)) return out;
        const vec::Vec2 a = points[pick[0]];
        const vec::Vec2 b = points[pick[1]];
        const vec::Vec2 dir = b - a;
        if (dir.length() <= 1e-12) continue;
        std::vector<vec::Vec2> inliers;
        for (const vec::Vec2& p : points) {
            if (detail::point_line_distance(p, a, dir) <= threshold) inliers.push_back(p);
        }
        if (inliers.size() > best_inliers.size()) best_inliers = std::move(inliers);
    }
    if (best_inliers.size() < 2) return out;

    // 精修：对全部内点做 2D PCA，最大特征值方向即直线方向。
    std::vector<double> flat;
    flat.reserve(best_inliers.size() * 2);
    for (const vec::Vec2& p : best_inliers) {
        flat.push_back(p.x);
        flat.push_back(p.y);
    }
    const PcaResult model = pca(flat, best_inliers.size(), 2);
    if (!model.ok) return out;
    out.direction = vec::Vec2{model.components[0], model.components[1]}.normalized();
    out.point = vec::Vec2{model.mean[0], model.mean[1]};
    out.inliers = best_inliers.size();

    double acc = 0.0;
    for (const vec::Vec2& p : best_inliers) {
        const double d = detail::point_line_distance(p, out.point, out.direction);
        acc += d * d;
    }
    out.rms = std::sqrt(acc / static_cast<double>(best_inliers.size()));
    out.ok = true;
    return out;
}

// 圆拟合：3 点假设 + 全部内点的代数（Kasa）最小二乘。
[[nodiscard]] inline Circle2Model fit_circle_2d(std::span<const vec::Vec2> points, double threshold,
                                                int iterations = 300,
                                                std::uint32_t seed = 0x9e3779b9u) {
    Circle2Model out;
    if (points.size() < 4 || !(threshold > 0.0)) return out;

    Xorshift32 rng(seed);
    std::vector<std::size_t> pick;
    std::vector<vec::Vec2> best_inliers;
    for (int it = 0; it < iterations; ++it) {
        if (!sample_indices(rng, points.size(), 3, pick)) return out;
        vec::Vec2 center;
        double radius = 0.0;
        if (!detail::circumcircle(points[pick[0]], points[pick[1]], points[pick[2]], center, radius)) {
            continue;
        }
        std::vector<vec::Vec2> inliers;
        for (const vec::Vec2& p : points) {
            if (std::abs((p - center).length() - radius) <= threshold) inliers.push_back(p);
        }
        if (inliers.size() > best_inliers.size()) best_inliers = std::move(inliers);
    }
    if (best_inliers.size() < 3) return out;

    // 代数拟合：2a x + 2b y + c = x² + y²，解 (a, b, c)，圆心 (a, b)，r = √(c + a² + b²)。
    const std::size_t m = best_inliers.size();
    std::vector<double> a(m * 3);
    std::vector<double> b(m);
    for (std::size_t i = 0; i < m; ++i) {
        const vec::Vec2& p = best_inliers[i];
        a[i * 3 + 0] = 2.0 * p.x;
        a[i * 3 + 1] = 2.0 * p.y;
        a[i * 3 + 2] = 1.0;
        b[i] = p.x * p.x + p.y * p.y;
    }
    double sol[3] = {0.0, 0.0, 0.0};
    if (!matrix::least_squares(a, m, 3, b, std::span<double>(sol, 3))) return out;
    const double r2 = sol[2] + sol[0] * sol[0] + sol[1] * sol[1];
    if (!(r2 > 0.0)) return out;

    out.center = vec::Vec2{sol[0], sol[1]};
    out.radius = std::sqrt(r2);
    out.inliers = m;
    double acc = 0.0;
    for (const vec::Vec2& p : best_inliers) {
        const double d = (p - out.center).length() - out.radius;
        acc += d * d;
    }
    out.rms = std::sqrt(acc / static_cast<double>(m));
    out.ok = true;
    return out;
}

// 平面拟合：3 点假设 + 全部内点的 PCA 精修。
[[nodiscard]] inline PlaneModel3 fit_plane_3d(std::span<const vec::Vec3> points, double threshold,
                                              int iterations = 300,
                                              std::uint32_t seed = 0x9e3779b9u) {
    PlaneModel3 out;
    if (points.size() < 4 || !(threshold > 0.0)) return out;

    Xorshift32 rng(seed);
    std::vector<std::size_t> pick;
    std::vector<vec::Vec3> best_inliers;
    for (int it = 0; it < iterations; ++it) {
        if (!sample_indices(rng, points.size(), 3, pick)) return out;
        const vec::Vec3 u = points[pick[1]] - points[pick[0]];
        const vec::Vec3 v = points[pick[2]] - points[pick[0]];
        const vec::Vec3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const double len = n.length();
        if (len <= 1e-12) continue;
        const vec::Vec3 normal = n / len;
        const double offset = normal.dot(points[pick[0]]);
        std::vector<vec::Vec3> inliers;
        for (const vec::Vec3& p : points) {
            if (detail::point_plane_distance(p, normal, offset) <= threshold) inliers.push_back(p);
        }
        if (inliers.size() > best_inliers.size()) best_inliers = std::move(inliers);
    }
    if (best_inliers.size() < 3) return out;

    const PlaneModel refined = fit_plane(best_inliers);
    if (!refined.ok) return out;
    out.normal = refined.normal;
    out.offset = refined.offset;
    out.inliers = best_inliers.size();
    out.rms = refined.rms;
    out.ok = true;
    return out;
}

// 球拟合：4 点假设（解 3×3 线性系统）+ 全部内点的线性最小二乘。
[[nodiscard]] inline SphereModel fit_sphere_3d(std::span<const vec::Vec3> points, double threshold,
                                               int iterations = 300,
                                               std::uint32_t seed = 0x9e3779b9u) {
    SphereModel out;
    if (points.size() < 5 || !(threshold > 0.0)) return out;

    Xorshift32 rng(seed);
    std::vector<std::size_t> pick;
    std::vector<vec::Vec3> best_inliers;
    for (int it = 0; it < iterations; ++it) {
        if (!sample_indices(rng, points.size(), 4, pick)) return out;
        const vec::Vec3& p0 = points[pick[0]];
        double a[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
        double b[3] = {0, 0, 0};
        for (std::size_t row = 0; row < 3; ++row) {
            const vec::Vec3 diff = points[pick[row + 1]] - p0;
            for (std::size_t col = 0; col < 3; ++col) a[row * 3 + col] = 2.0 * diff[col];
            b[row] = diff.dot(points[pick[row + 1]] + p0);
        }
        double c[3] = {0, 0, 0};
        if (!matrix::lu_solve(matrix::lu_decompose(std::span<const double>(a, 9), 3),
                              std::span<const double>(b, 3), std::span<double>(c, 3))) {
            continue;
        }
        const vec::Vec3 center{c[0], c[1], c[2]};
        const double radius = (p0 - center).length();
        if (!(radius > 0.0)) continue;
        std::vector<vec::Vec3> inliers;
        for (const vec::Vec3& p : points) {
            if (std::abs((p - center).length() - radius) <= threshold) inliers.push_back(p);
        }
        if (inliers.size() > best_inliers.size()) best_inliers = std::move(inliers);
    }
    if (best_inliers.size() < 4) return out;

    const std::size_t m = best_inliers.size();
    std::vector<double> a(m * 4);
    std::vector<double> b(m);
    for (std::size_t i = 0; i < m; ++i) {
        const vec::Vec3& p = best_inliers[i];
        a[i * 4 + 0] = 2.0 * p.x;
        a[i * 4 + 1] = 2.0 * p.y;
        a[i * 4 + 2] = 2.0 * p.z;
        a[i * 4 + 3] = 1.0;
        b[i] = p.dot(p);
    }
    double sol[4] = {0.0, 0.0, 0.0, 0.0};
    if (!matrix::least_squares(a, m, 4, b, std::span<double>(sol, 4))) return out;
    const double r2 =
        sol[3] + sol[0] * sol[0] + sol[1] * sol[1] + sol[2] * sol[2];
    if (!(r2 > 0.0)) return out;

    out.center = vec::Vec3{sol[0], sol[1], sol[2]};
    out.radius = std::sqrt(r2);
    out.inliers = m;
    double acc = 0.0;
    for (const vec::Vec3& p : best_inliers) {
        const double d = (p - out.center).length() - out.radius;
        acc += d * d;
    }
    out.rms = std::sqrt(acc / static_cast<double>(m));
    out.ok = true;
    return out;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_RANSAC_HPP
