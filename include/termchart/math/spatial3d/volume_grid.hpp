// volume_grid.hpp —— 稠密标量场网格（header-only）
//
// 等值面提取（marching cubes）、体渲染、SDF 采样的公共底座：规则网格 + 标量值，
// 查询用三线性插值，梯度用中心差分。故意只支持**轴对齐规则网格**——稀疏/自适应
// 网格的复杂度在终端渲染场景里完全换不回收益。
#ifndef TERMCHART_MATH_SPATIAL3D_VOLUME_GRID_HPP
#define TERMCHART_MATH_SPATIAL3D_VOLUME_GRID_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

class VolumeGrid {
public:
    VolumeGrid() = default;

    // dims 是各轴样本数（>=2），origin 是样本 (0,0,0) 的世界坐标，spacing 是样本间距。
    VolumeGrid(std::size_t nx, std::size_t ny, std::size_t nz, const Vec3& origin = {},
               const Vec3& spacing = {1.0, 1.0, 1.0})
        : nx_(nx), ny_(ny), nz_(nz), origin_(origin), spacing_(spacing) {
        values_.assign(nx_ * ny_ * nz_, 0.0);
    }

    [[nodiscard]] std::size_t nx() const noexcept { return nx_; }
    [[nodiscard]] std::size_t ny() const noexcept { return ny_; }
    [[nodiscard]] std::size_t nz() const noexcept { return nz_; }
    [[nodiscard]] const Vec3& origin() const noexcept { return origin_; }
    [[nodiscard]] const Vec3& spacing() const noexcept { return spacing_; }
    [[nodiscard]] std::vector<double>& values() noexcept { return values_; }
    [[nodiscard]] const std::vector<double>& values() const noexcept { return values_; }

    [[nodiscard]] std::size_t index(std::size_t x, std::size_t y, std::size_t z) const noexcept {
        return (z * ny_ + y) * nx_ + x;
    }

    [[nodiscard]] bool contains_index(std::size_t x, std::size_t y, std::size_t z) const noexcept {
        return x < nx_ && y < ny_ && z < nz_;
    }

    double& at(std::size_t x, std::size_t y, std::size_t z) noexcept {
        return values_[index(x, y, z)];
    }

    [[nodiscard]] double at(std::size_t x, std::size_t y, std::size_t z) const noexcept {
        return values_[index(x, y, z)];
    }

    // 越界访问夹到边界（等值面提取时角标 ±1 很常见，夹边比到处判界更省事）。
    [[nodiscard]] double at_clamped(int x, int y, int z) const noexcept {
        const int cx = clamp_int(x, static_cast<int>(nx_));
        const int cy = clamp_int(y, static_cast<int>(ny_));
        const int cz = clamp_int(z, static_cast<int>(nz_));
        return values_[index(static_cast<std::size_t>(cx), static_cast<std::size_t>(cy), static_cast<std::size_t>(cz))];
    }

    // 网格坐标 -> 世界坐标。
    [[nodiscard]] Vec3 to_world(double gx, double gy, double gz) const noexcept {
        return {origin_.x + gx * spacing_.x, origin_.y + gy * spacing_.y, origin_.z + gz * spacing_.z};
    }

    // 世界坐标 -> 网格坐标（未夹紧，调用方自行判断是否在网格内）。
    [[nodiscard]] Vec3 to_grid(const Vec3& p) const noexcept {
        return {(p.x - origin_.x) / (spacing_.x != 0.0 ? spacing_.x : 1.0),
                (p.y - origin_.y) / (spacing_.y != 0.0 ? spacing_.y : 1.0),
                (p.z - origin_.z) / (spacing_.z != 0.0 ? spacing_.z : 1.0)};
    }

    [[nodiscard]] bool in_grid(const Vec3& g) const noexcept {
        return g.x >= 0.0 && g.y >= 0.0 && g.z >= 0.0 && g.x <= static_cast<double>(nx_ - 1) &&
               g.y <= static_cast<double>(ny_ - 1) && g.z <= static_cast<double>(nz_ - 1);
    }

    // 三线性插值（网格坐标）；越界夹边。
    [[nodiscard]] double sample(double gx, double gy, double gz) const noexcept {
        if (values_.empty()) return 0.0;
        const int x0 = std::max(0, std::min(static_cast<int>(nx_) - 1, static_cast<int>(std::floor(gx))));
        const int y0 = std::max(0, std::min(static_cast<int>(ny_) - 1, static_cast<int>(std::floor(gy))));
        const int z0 = std::max(0, std::min(static_cast<int>(nz_) - 1, static_cast<int>(std::floor(gz))));
        const int x1 = clamp_int(x0 + 1, static_cast<int>(nx_));
        const int y1 = clamp_int(y0 + 1, static_cast<int>(ny_));
        const int z1 = clamp_int(z0 + 1, static_cast<int>(nz_));
        const double tx = clamp01(gx - static_cast<double>(x0));
        const double ty = clamp01(gy - static_cast<double>(y0));
        const double tz = clamp01(gz - static_cast<double>(z0));

        auto L = [&](int xa, int ya, int za, int xb, int yb, int zb, double t) {
            const double a = values_[index(static_cast<std::size_t>(xa), static_cast<std::size_t>(ya),
                                           static_cast<std::size_t>(za))];
            const double b = values_[index(static_cast<std::size_t>(xb), static_cast<std::size_t>(yb),
                                           static_cast<std::size_t>(zb))];
            return a + (b - a) * t;
        };
        // 先 x、再 y、最后 z 的三次一维插值。
        const double c00 = L(x0, y0, z0, x1, y0, z0, tx);
        const double c10 = L(x0, y1, z0, x1, y1, z0, tx);
        const double c01 = L(x0, y0, z1, x1, y0, z1, tx);
        const double c11 = L(x0, y1, z1, x1, y1, z1, tx);
        const double c0 = c00 + (c10 - c00) * ty;
        const double c1 = c01 + (c11 - c01) * ty;
        return c0 + (c1 - c0) * tz;
    }

    [[nodiscard]] double sample_world(const Vec3& p) const noexcept {
        const Vec3 g = to_grid(p);
        return sample(g.x, g.y, g.z);
    }

    // 梯度（世界空间），中心差分；边界用前向/后向差分。
    [[nodiscard]] Vec3 gradient_world(const Vec3& p) const noexcept {
        const Vec3 g = to_grid(p);
        const int x = static_cast<int>(std::floor(g.x));
        const int y = static_cast<int>(std::floor(g.y));
        const int z = static_cast<int>(std::floor(g.z));
        const double dx = derivative(x, y, z, 0);
        const double dy = derivative(x, y, z, 1);
        const double dz = derivative(x, y, z, 2);
        return {dx / safe(spacing_.x), dy / safe(spacing_.y), dz / safe(spacing_.z)};
    }

    // 整个网格的标量范围（自动取景/色标用）。
    void value_range(double& lo, double& hi) const noexcept {
        lo = 0.0;
        hi = 0.0;
        if (values_.empty()) return;
        lo = hi = values_[0];
        for (double v : values_) {
            lo = std::fmin(lo, v);
            hi = std::fmax(hi, v);
        }
    }

private:
    [[nodiscard]] double derivative(int x, int y, int z, int axis) const noexcept {
        const int lim = axis == 0 ? static_cast<int>(nx_) : (axis == 1 ? static_cast<int>(ny_) : static_cast<int>(nz_));
        const int c = axis == 0 ? x : (axis == 1 ? y : z);
        const int fwd = std::min(lim - 1, c + 1);
        const int bwd = std::max(0, c - 1);
        const double a = axis == 0 ? at_clamped(fwd, y, z) : (axis == 1 ? at_clamped(x, fwd, z) : at_clamped(x, y, fwd));
        const double b = axis == 0 ? at_clamped(bwd, y, z) : (axis == 1 ? at_clamped(x, bwd, z) : at_clamped(x, y, bwd));
        const double h = (fwd == c ? 1.0 : (bwd == c ? 1.0 : 2.0));  // 单侧差分跨度 1，中心差分跨度 2
        return (a - b) / h;
    }

    [[nodiscard]] static double clamp01(double v) noexcept {
        return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
    }
    [[nodiscard]] static int clamp_int(int v, int lim) noexcept { return v < 0 ? 0 : (v >= lim ? lim - 1 : v); }
    [[nodiscard]] static double safe(double v) noexcept { return std::fabs(v) > 1e-15 ? v : 1.0; }

    std::size_t nx_ = 0;
    std::size_t ny_ = 0;
    std::size_t nz_ = 0;
    Vec3 origin_{};
    Vec3 spacing_{1.0, 1.0, 1.0};
    std::vector<double> values_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_VOLUME_GRID_HPP
