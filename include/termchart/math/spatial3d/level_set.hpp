// level_set.hpp —— 水平集方程（header-only）
//
// 三种操作，都直接在 VolumeGrid 上跑：
//   1. level_set_advance(phi, dt, speed)    —— φ_t + F|∇φ| = 0，一阶 Godunov 迎风；
//   2. level_set_reinitialize(phi)          —— 用 fast_marching 在内外两侧各跑一次
//                                              单位速度到达时间，得到**精确到一阶**的符号距离，
//                                              比 PDE 重初始化（φ_τ + sign(φ0)(|∇φ|−1) = 0）
//                                              少一套 CFL 与收敛判据；
//   3. level_set_curvature_flow(phi, dt, w) —— φ_t = −w·κ|∇φ|，κ = div(∇φ/|∇φ|)，
//                                              把界面往曲率中心拉（平滑尖刺）。
//
// 为什么重初始化走 FMM 而不是 PDE：PDE 版本要跑几十步、要盯 CFL、还可能在界面附近
// 把零水平集推出原本位置；FMM 版本只解一次程函方程，零水平集位置由种子（符号变化处）
// 决定，天然不动。代价是内外两侧速度场是"单位速度"，不做局部速度修正（不需要）。
#ifndef TERMCHART_MATH_SPATIAL3D_LEVEL_SET_HPP
#define TERMCHART_MATH_SPATIAL3D_LEVEL_SET_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/fast_marching.hpp"
#include "termchart/math/spatial3d/marching_tetrahedra.hpp"
#include "termchart/math/spatial3d/volume_grid.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// Godunov 迎风 |∇φ|：F > 0 时取 max(D⁻φ,0) 与 min(D⁺φ,0)，F < 0 时取相反。
[[nodiscard]] inline double godunov_grad(const VolumeGrid& phi, std::size_t x, std::size_t y,
                                         std::size_t z, double f) {
    const std::size_t dims[3] = {phi.nx(), phi.ny(), phi.nz()};
    const std::size_t idx[3] = {x, y, z};
    const Vec3 sp = phi.spacing();
    const double h[3] = {std::fabs(sp.x) > 0.0 ? std::fabs(sp.x) : 1.0,
                         std::fabs(sp.y) > 0.0 ? std::fabs(sp.y) : 1.0,
                         std::fabs(sp.z) > 0.0 ? std::fabs(sp.z) : 1.0};

    double sum = 0.0;
    for (int axis = 0; axis < 3; ++axis) {
        const double c = phi.at(idx[0], idx[1], idx[2]);
        double dm = 0.0;  // 后向差分
        double dp = 0.0;  // 前向差分
        if (idx[axis] > 0) {
            std::size_t m[3] = {idx[0], idx[1], idx[2]};
            m[axis] -= 1;
            dm = (c - phi.at(m[0], m[1], m[2])) / h[axis];
        }
        if (idx[axis] + 1 < dims[axis]) {
            std::size_t p[3] = {idx[0], idx[1], idx[2]};
            p[axis] += 1;
            dp = (phi.at(p[0], p[1], p[2]) - c) / h[axis];
        }
        double term = 0.0;
        if (f > 0.0) {
            const double a = std::fmax(dm, 0.0);
            const double b = std::fmin(dp, 0.0);
            term = std::fmax(a * a, b * b);
        } else if (f < 0.0) {
            const double a = std::fmin(dm, 0.0);
            const double b = std::fmax(dp, 0.0);
            term = std::fmax(a * a, b * b);
        }
        sum += term;
    }
    return std::sqrt(sum);
}

}  // namespace detail

// 一步演化：φ ← φ − dt·F·|∇φ|。speed 以世界坐标 (x,y,z) 为参数返回 F（可为负）。
// 返回实际使用的 dt（按 CFL 缩放后），便于调用方累积真实时间。
template <typename SpeedFn>
double level_set_advance(VolumeGrid& phi, double dt, SpeedFn&& speed, double cfl = 0.4) {
    const std::size_t nx = phi.nx(), ny = phi.ny(), nz = phi.nz();
    if (nx == 0 || ny == 0 || nz == 0 || !(dt > 0.0)) return 0.0;

    const Vec3 sp = phi.spacing();
    const double h_min = std::fmax(1e-12, std::fmin(std::fabs(sp.x),
                                                   std::fmin(std::fabs(sp.y), std::fabs(sp.z))));

    // 先探一遍速度量级，做 CFL 限制：dt ≤ cfl·h / max|F|。
    double max_f = 0.0;
    for (std::size_t z = 0; z < nz; ++z) {
        for (std::size_t y = 0; y < ny; ++y) {
            for (std::size_t x = 0; x < nx; ++x) {
                const Vec3 p = phi.to_world(static_cast<double>(x), static_cast<double>(y),
                                            static_cast<double>(z));
                max_f = std::fmax(max_f, std::fabs(static_cast<double>(speed(p))));
            }
        }
    }
    double step = dt;
    if (max_f > 0.0) step = std::fmin(dt, cfl * h_min / max_f);
    if (!(step > 0.0)) return 0.0;

    std::vector<double> next(phi.values().size(), 0.0);
    for (std::size_t z = 0; z < nz; ++z) {
        for (std::size_t y = 0; y < ny; ++y) {
            for (std::size_t x = 0; x < nx; ++x) {
                const Vec3 p = phi.to_world(static_cast<double>(x), static_cast<double>(y),
                                            static_cast<double>(z));
                const double f = static_cast<double>(speed(p));
                const double g = detail::godunov_grad(phi, x, y, z, f);
                const std::size_t id = (z * ny + y) * nx + x;
                next[id] = phi.values()[id] - step * f * g;
            }
        }
    }
    phi.values() = std::move(next);
    return step;
}

// 曲率流：φ ← φ − dt·w·κ·|∇φ|，κ = div(∇φ/|∇φ|)。w 越大平滑越强。
inline double level_set_curvature_flow(VolumeGrid& phi, double dt, double weight = 1.0, double cfl = 0.25) {
    const std::size_t nx = phi.nx(), ny = phi.ny(), nz = phi.nz();
    if (nx < 3 || ny < 3 || nz < 3 || !(dt > 0.0)) return 0.0;
    const Vec3 sp = phi.spacing();
    const double h_min = std::fmax(1e-12, std::fmin(std::fabs(sp.x),
                                                   std::fmin(std::fabs(sp.y), std::fabs(sp.z))));
    const double step = std::fmin(dt, cfl * h_min * h_min / std::fmax(1e-12, std::fabs(weight)));

    std::vector<double> next = phi.values();
    for (std::size_t z = 1; z + 1 < nz; ++z) {
        for (std::size_t y = 1; y + 1 < ny; ++y) {
            for (std::size_t x = 1; x + 1 < nx; ++x) {
                // 中心差分算 ∇φ 与 |∇φ|。
                const double gx = (phi.at(x + 1, y, z) - phi.at(x - 1, y, z)) * 0.5;
                const double gy = (phi.at(x, y + 1, z) - phi.at(x, y - 1, z)) * 0.5;
                const double gz = (phi.at(x, y, z + 1) - phi.at(x, y, z - 1)) * 0.5;
                const double mag = std::sqrt(gx * gx + gy * gy + gz * gz);
                if (!(mag > 1e-12)) continue;
                // κ = div(∇φ/|∇φ|)，用中心差分的散度（对平滑场足够）。
                const auto unit = [&](std::size_t cx, std::size_t cy, std::size_t cz) {
                    const double ax = (phi.at(cx + 1, cy, cz) - phi.at(cx - 1, cy, cz)) * 0.5;
                    const double ay = (phi.at(cx, cy + 1, cz) - phi.at(cx, cy - 1, cz)) * 0.5;
                    const double az = (phi.at(cx, cy, cz + 1) - phi.at(cx, cy, cz - 1)) * 0.5;
                    const double m = std::sqrt(ax * ax + ay * ay + az * az);
                    if (!(m > 1e-12)) return std::array<double, 3>{0.0, 0.0, 0.0};
                    return std::array<double, 3>{ax / m, ay / m, az / m};
                };
                const auto uxp = unit(x + 1, y, z);
                const auto uxm = unit(x - 1, y, z);
                const auto uyp = unit(x, y + 1, z);
                const auto uym = unit(x, y - 1, z);
                const auto uzp = unit(x, y, z + 1);
                const auto uzm = unit(x, y, z - 1);
                const double kappa = (uxp[0] - uxm[0] + uyp[1] - uym[1] + uzp[2] - uzm[2]) * 0.5;
                const std::size_t id = (z * ny + y) * nx + x;
                next[id] = phi.values()[id] - step * weight * kappa * mag;
            }
        }
    }
    phi.values() = std::move(next);
    return step;
}

// 重初始化为符号距离：取 φ 的符号变化处作为种子，内外两侧各跑一次 FMM。
// 返回 false 表示没有零水平集（全正或全负），此时按常值距离场填充。
inline bool level_set_reinitialize(VolumeGrid& phi, double iso = 0.0) {
    const std::size_t nx = phi.nx(), ny = phi.ny(), nz = phi.nz();
    if (nx < 2 || ny < 2 || nz < 2) return false;

    std::vector<std::array<std::size_t, 3>> inside_seeds;   // φ <= iso 一侧，距离 = 0 的界面格点
    std::vector<std::array<std::size_t, 3>> outside_seeds;

    // 界面上没有"格点"恰好在 iso 上，因此把符号变化的相邻对里、离 iso 更近的那个
    // 格点当作种子：它的 φ 与 0 的偏差不超过半格，FMM 从它出发即可。
    for (std::size_t z = 0; z < nz; ++z) {
        for (std::size_t y = 0; y < ny; ++y) {
            for (std::size_t x = 0; x < nx; ++x) {
                const double c = phi.at(x, y, z);
                bool near_interface = false;
                bool inward = c <= iso;
                const std::size_t dims[3] = {nx, ny, nz};
                const std::size_t idx[3] = {x, y, z};
                for (int axis = 0; axis < 3 && !near_interface; ++axis) {
                    for (int d = -1; d <= 1; d += 2) {
                        const long long n = static_cast<long long>(idx[axis]) + d;
                        if (n < 0 || n >= static_cast<long long>(dims[axis])) continue;
                        std::size_t nb[3] = {x, y, z};
                        nb[axis] = static_cast<std::size_t>(n);
                        if ((phi.at(nb[0], nb[1], nb[2]) <= iso) != inward) {
                            near_interface = true;
                            break;
                        }
                    }
                }
                if (!near_interface) continue;
                if (inward) {
                    inside_seeds.push_back({x, y, z});
                } else {
                    outside_seeds.push_back({x, y, z});
                }
            }
        }
    }
    if (inside_seeds.empty() && outside_seeds.empty()) {
        // 没有界面：按到边界/常值的距离填充，保证场仍是"距离量纲"。
        double lo = phi.values().empty() ? 0.0 : *std::min_element(phi.values().begin(), phi.values().end());
        double hi = phi.values().empty() ? 0.0 : *std::max_element(phi.values().begin(), phi.values().end());
        const double fill = (std::fabs(lo) > std::fabs(hi)) ? -1.0 : 1.0;
        std::fill(phi.values().begin(), phi.values().end(), fill);
        return false;
    }

    std::vector<double> dist(phi.values().size(), 0.0);
    for (std::size_t id = 0; id < dist.size(); ++id) dist[id] = 1e30;

    if (!inside_seeds.empty()) {
        VolumeGrid speed(nx, ny, nz, phi.origin(), phi.spacing());
        for (double& v : speed.values()) v = 1.0;
        const FastMarchingResult fm = fast_marching(speed, inside_seeds);
        for (std::size_t id = 0; id < dist.size(); ++id) {
            dist[id] = std::fmin(dist[id], fm.time[id]);
        }
    }
    if (!outside_seeds.empty()) {
        VolumeGrid speed(nx, ny, nz, phi.origin(), phi.spacing());
        for (double& v : speed.values()) v = 1.0;
        const FastMarchingResult fm = fast_marching(speed, outside_seeds);
        // 外侧距离取较大者没有意义：两侧合并用"离界面最近的那一侧"，
        // 也就是两侧各跑一次后取 min，再按原符号赋号。
        std::vector<double> merged = dist;
        for (std::size_t id = 0; id < dist.size(); ++id) {
            merged[id] = std::fmin(dist[id], fm.time[id]);
        }
        dist = std::move(merged);
    }

    // 两侧各跑一次 FMM 后取 min = 到零水平集的最近距离；符号沿用原 φ。
    for (std::size_t id = 0; id < dist.size(); ++id) {
        const double sign = (phi.values()[id] <= iso) ? -1.0 : 1.0;
        phi.values()[id] = sign * std::fabs(dist[id]);
    }
    return true;
}

// 便捷：把 φ 的某等值面抽成网格（四分解剖，天然水密）。
[[nodiscard]] inline Mesh3 level_set_mesh(const VolumeGrid& phi, double iso = 0.0) {
    return march_tetrahedra(phi, iso);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_LEVEL_SET_HPP
