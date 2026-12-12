// fast_marching.hpp —— 快速行进法（FMM，header-only）
//
// 解程函方程 |∇T| = 1 / F：给定速度场 F > 0 与种子点（T = 0），求每个格点的到达时间。
// F ≡ 1 时 T 就是测地距离场 —— 距离场 → 等值面（marching_*）→ 终端可视化，一条链。
//
// 实现要点（一阶 Godunov 迎风 + 二叉堆 + 惰性删除）：
//   * 每轴只取"已被确定（accepted）"邻点里最小的两个时间，按可用轴数解 1/2/3 维
//     一元二次，判别式为负就降维；
//   * 堆里是暂定时间，弹出最小者即可确定（单调性，Dijkstra 式），一次扫完不迭代；
//   * 惰性删除代替可减键堆：弹出时比较暂定值与当前值即可判过期。
//
// 精度取舍：一阶迎风在轴向对齐界面上精确，对角方向 O(h) 误差（优于快速扫描，
// 劣于二阶 FMM）。图表用例够用；要更高精度请换二阶迎风，本文件刻意不展开。
// 各向异性间距会破坏 Godunov 单侧差分的简单形式，故用平均格距 h。
#ifndef TERMCHART_MATH_SPATIAL3D_FAST_MARCHING_HPP
#define TERMCHART_MATH_SPATIAL3D_FAST_MARCHING_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/volume_grid.hpp"

namespace termchart::math::spatial3d {

struct FastMarchingResult {
    std::vector<double> time;     // 到达时间，与 grid.values() 同序
    std::size_t accepted = 0;     // 被确定的节点数
    std::size_t unreachable = 0;  // 被 F <= 0 的墙隔开的节点数
    double max_time = 0.0;
};

namespace detail {

inline double solve_eikonal_1d(double a, double h, double f) { return a + h / f; }

// 二维：(t−a)² + (t−b)² = (h/f)²，取较大根；判别式为负说明该方向不该参与，退化为一维。
inline double solve_eikonal_2d(double a, double b, double h, double f) {
    const double s = (a < b) ? a : b;
    const double l = (a < b) ? b : a;
    const double disc = 2.0 * h * h / (f * f) - (s - l) * (s - l);
    if (disc < 0.0) return solve_eikonal_1d(s, h, f);
    return 0.5 * (s + l + std::sqrt(disc));
}

inline double solve_eikonal_3d(double a, double b, double c, double h, double f) {
    double v[3] = {a, b, c};
    for (int i = 1; i < 3; ++i) {
        const double key = v[i];
        int j = i - 1;
        while (j >= 0 && v[j] > key) {
            v[j + 1] = v[j];
            --j;
        }
        v[j + 1] = key;
    }
    const double sum = v[0] + v[1] + v[2];
    const double sum2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    const double disc = sum * sum - 3.0 * (sum2 - h * h / (f * f));
    if (disc >= 0.0) {
        const double t = (sum + std::sqrt(disc)) / 3.0;
        if (t >= v[2]) return t;  // 根必须不小于最大方向值，否则该方向不参与
    }
    return solve_eikonal_2d(v[2], v[0], h, f);
}

}  // namespace detail

// 返回 time 场。种子的 T = 0；种子自身的 F 不参与计算。
inline FastMarchingResult fast_marching(const VolumeGrid& speed,
                                       const std::vector<std::array<std::size_t, 3>>& seeds,
                                       double h_in = 0.0) {
    FastMarchingResult out;
    const std::size_t nx = speed.nx(), ny = speed.ny(), nz = speed.nz();
    const std::size_t total = nx * ny * nz;
    constexpr double kInf = std::numeric_limits<double>::infinity();
    out.time.assign(total, kInf);
    if (total == 0) return out;

    const Vec3 sp = speed.spacing();
    const double h = (h_in > 0.0) ? h_in
                                  : std::fmax(1e-12, (std::fabs(sp.x) + std::fabs(sp.y) + std::fabs(sp.z)) / 3.0);

    const auto index = [nx, ny](std::size_t x, std::size_t y, std::size_t z) {
        return (z * ny + y) * nx + x;
    };

    std::vector<std::uint8_t> state(total, 0);  // 0 = far, 1 = trial, 2 = accepted
    using Item = std::pair<double, std::size_t>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;

    for (const auto& s : seeds) {
        if (s[0] >= nx || s[1] >= ny || s[2] >= nz) continue;
        const std::size_t id = index(s[0], s[1], s[2]);
        out.time[id] = 0.0;
        state[id] = 2;
        heap.emplace(0.0, id);
    }

    std::size_t coords[3];
    std::size_t dims[3] = {nx, ny, nz};

    const auto try_update = [&](std::size_t x, std::size_t y, std::size_t z) {
        const std::size_t id = index(x, y, z);
        if (state[id] == 2) return;
        coords[0] = x;
        coords[1] = y;
        coords[2] = z;

        // 每轴：accepted 邻居里的最小时间（升序只留最小即可，双方向取 min）。
        double cand[3];
        int axes = 0;
        for (int axis = 0; axis < 3; ++axis) {
            double best = kInf;
            for (int d = -1; d <= 1; d += 2) {
                const long long c = static_cast<long long>(coords[axis]) + d;
                if (c < 0 || c >= static_cast<long long>(dims[axis])) continue;
                std::size_t nb[3] = {coords[0], coords[1], coords[2]};
                nb[axis] = static_cast<std::size_t>(c);
                const std::size_t nid = index(nb[0], nb[1], nb[2]);
                if (state[nid] != 2) continue;
                const double t = out.time[nid];
                if (t < best) best = t;
            }
            if (best < kInf) cand[axes++] = best;
        }
        if (axes == 0) return;

        const double f = speed.at(x, y, z);
        if (!(f > 0.0)) return;  // F <= 0 就是墙

        double t = 0.0;
        if (axes == 1) {
            t = detail::solve_eikonal_1d(cand[0], h, f);
        } else if (axes == 2) {
            t = detail::solve_eikonal_2d(std::min(cand[0], cand[1]), std::max(cand[0], cand[1]), h, f);
        } else {
            t = detail::solve_eikonal_3d(cand[0], cand[1], cand[2], h, f);
        }
        if (!(t < out.time[id])) return;
        out.time[id] = t;
        state[id] = 1;
        heap.emplace(t, id);
    };

    const auto push_neighbors = [&](std::size_t x, std::size_t y, std::size_t z) {
        if (x > 0) try_update(x - 1, y, z);
        if (x + 1 < nx) try_update(x + 1, y, z);
        if (y > 0) try_update(x, y - 1, z);
        if (y + 1 < ny) try_update(x, y + 1, z);
        if (z > 0) try_update(x, y, z - 1);
        if (z + 1 < nz) try_update(x, y, z + 1);
    };

    for (const auto& s : seeds) {
        if (s[0] >= nx || s[1] >= ny || s[2] >= nz) continue;
        push_neighbors(s[0], s[1], s[2]);
    }

    while (!heap.empty()) {
        const Item item = heap.top();
        heap.pop();
        const double t = item.first;
        const std::size_t id = item.second;
        if (state[id] == 2) continue;    // 惰性删除
        if (t > out.time[id]) continue;  // 过期条目
        state[id] = 2;
        ++out.accepted;
        if (t > out.max_time) out.max_time = t;

        const std::size_t x = id % nx;
        const std::size_t y = (id / nx) % ny;
        const std::size_t z = id / (nx * ny);
        push_neighbors(x, y, z);
    }

    const double sentinel = std::isfinite(out.max_time) ? out.max_time + h : 1e30;
    for (double& t : out.time) {
        if (!std::isfinite(t)) {
            ++out.unreachable;
            t = sentinel;  // 给有限哨兵值，可直接当标量场喂 marching_*
        }
    }
    return out;
}

// 单位速度（F ≡ 1）的测地距离场：只需尺寸与种子，不必先造一张 speed 场。
inline FastMarchingResult geodesic_distance(std::size_t nx, std::size_t ny, std::size_t nz,
                                           const std::vector<std::array<std::size_t, 3>>& seeds,
                                           const Vec3& origin = {}, const Vec3& spacing = {1.0, 1.0, 1.0}) {
    VolumeGrid speed(nx, ny, nz, origin, spacing);
    for (double& v : speed.values()) v = 1.0;
    return fast_marching(speed, seeds);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_FAST_MARCHING_HPP
