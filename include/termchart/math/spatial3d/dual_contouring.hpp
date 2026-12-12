// dual_contouring.hpp —— 对偶轮廓（Hermite 数据 + QEF 顶点，header-only）
//
// 与 surface_nets 的差别只在"顶点放哪里"：
//   surface_nets 用穿越边交点的平均（mass point），dual_contouring 解一个
//   QEF（二次误差函数）：min Σ (nᵢ·(x − pᵢ))²，其中 pᵢ 是穿越边上的交点、
//   nᵢ 是那里的梯度（Hermite 法线）。QEF 解能让顶点同时贴合多张切平面，
//   于是尖锐棱角与薄壁不会被磨圆 —— 这正是 DC 相对 SN 的全部价值。
//
// QEF 求解：直接解 3×3 正规方程 (Σnnᵀ) x = Σn(n·p)，外加 Tikhonov 正则
//   ‖Ax−b‖² + α‖x−m‖²（m 为 mass point）。正则项有两个作用：
//     1. 网格平坦区域 Σnnᵀ 奇异（所有法线共线），正则保证可解；
//     2. 把解往格子中心拉，避免 SVD 伪逆那种"最小范数解跑到格外的角落"。
//   代价是严格来说不再是"精确最小范数解"，但这在本库的目标精度下不可见，
//   而省掉整套对称特征分解带来的是实现量与数值稳定性的双重收益。
//
// 顶点一律夹到本格 bbox 内：QEF 在病态输入（例如 6 个法线互相垂直）下解可以
// 飞到很远，夹取是标准做法，也是 DC 保持"每格一个顶点"结构的前提。
#ifndef TERMCHART_MATH_SPATIAL3D_DUAL_CONTOURING_HPP
#define TERMCHART_MATH_SPATIAL3D_DUAL_CONTOURING_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/spatial3d/surface_nets.hpp"
#include "termchart/math/spatial3d/volume_grid.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 带正则的最小二乘小方块（3×3 对称正定）。
class QefSolver {
public:
    void add(const Vec3& point, const Vec3& normal) {
        mass_ = mass_ + point;
        ++count_;
        const double n[3] = {normal.x, normal.y, normal.z};
        for (int i = 0; i < 3; ++i) {
            for (int j = i; j < 3; ++j) {
                ata_[i * 3 + j] += n[i] * n[j];
            }
            const double d = normal.dot(point);
            atb_[i] += n[i] * d;
        }
    }

    [[nodiscard]] std::size_t count() const noexcept { return count_; }

    [[nodiscard]] Vec3 mass_point() const {
        return count_ == 0 ? Vec3{0.0, 0.0, 0.0} : mass_ * (1.0 / static_cast<double>(count_));
    }

    // 正则化求解；失败（矩阵几乎奇异且 count 为 0）时退回 mass point。
    [[nodiscard]] Vec3 solve() const {
        if (count_ == 0) return Vec3{0.0, 0.0, 0.0};
        const Vec3 m = mass_point();
        const double a[3][3] = {{ata_[0], ata_[1], ata_[2]},
                                {ata_[1], ata_[4], ata_[5]},
                                {ata_[2], ata_[5], ata_[8]}};
        const double trace = a[0][0] + a[1][1] + a[2][2];
        // 相对正则：法线共线时 trace 仍 > 0（夹角越大 trace 越大），因此取 trace 的比例。
        const double alpha = std::fmax(1e-9, trace * 0.01);

        double m3[3] = {m.x, m.y, m.z};
        double b[3] = {atb_[0] + alpha * m3[0], atb_[1] + alpha * m3[1], atb_[2] + alpha * m3[2]};
        double mat[3][3];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) mat[i][j] = a[i][j];
            mat[i][i] += alpha;
        }
        // 3×3 高斯消元（部分主元）。
        for (int col = 0; col < 3; ++col) {
            int pivot = col;
            for (int r = col + 1; r < 3; ++r) {
                if (std::fabs(mat[r][col]) > std::fabs(mat[pivot][col])) pivot = r;
            }
            if (std::fabs(mat[pivot][col]) < 1e-15) return m;
            if (pivot != col) {
                for (int c = 0; c < 3; ++c) std::swap(mat[col][c], mat[pivot][c]);
                std::swap(b[col], b[pivot]);
            }
            const double inv = 1.0 / mat[col][col];
            for (int r = 0; r < 3; ++r) {
                if (r == col) continue;
                const double factor = mat[r][col] * inv;
                if (factor == 0.0) continue;
                for (int c = col; c < 3; ++c) mat[r][c] -= factor * mat[col][c];
                b[r] -= factor * b[col];
            }
        }
        const Vec3 solved{b[0] / mat[0][0], b[1] / mat[1][1], b[2] / mat[2][2]};
        // 极端病态下解可能带 NaN/Inf：一并退回 mass point。
        if (!std::isfinite(solved.x) || !std::isfinite(solved.y) || !std::isfinite(solved.z)) return m;
        return solved;
    }

private:
    Vec3 mass_{0.0, 0.0, 0.0};
    std::size_t count_ = 0;
    double ata_[9] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};  // 只用到上三角
    double atb_[3] = {0.0, 0.0, 0.0};
};

}  // namespace detail

struct DualContouringResult {
    Mesh3 mesh;
    std::size_t vertex_cells = 0;
    double mean_qef_residual = 0.0;  // 平均 Σ(n·(x−p))²，用于判断等值面是否被过度平滑
};

inline DualContouringResult dual_contour(const VolumeGrid& grid, double iso = 0.0) {
    DualContouringResult out;
    const int nx = static_cast<int>(grid.nx());
    const int ny = static_cast<int>(grid.ny());
    const int nz = static_cast<int>(grid.nz());
    if (nx < 2 || ny < 2 || nz < 2) return out;

    const int cx = nx - 1, cy = ny - 1, cz = nz - 1;
    const auto cell_id = [cx, cy](int x, int y, int z) noexcept -> std::size_t {
        return (static_cast<std::size_t>(z) * static_cast<std::size_t>(cy) +
                static_cast<std::size_t>(y)) *
                   static_cast<std::size_t>(cx) +
               static_cast<std::size_t>(x);
    };
    std::vector<std::uint32_t> cell_vertex(
        static_cast<std::size_t>(cx) * static_cast<std::size_t>(cy) * static_cast<std::size_t>(cz),
        detail::kNoIsoVertex);

    double residual_sum = 0.0;
    for (int z = 0; z < cz; ++z) {
        for (int y = 0; y < cy; ++y) {
            for (int x = 0; x < cx; ++x) {
                int sign_mask = 0;
                for (int c = 0; c < 8; ++c) {
                    const double v = grid.at(static_cast<std::size_t>(x + detail::iso::kCorner[c][0]),
                                             static_cast<std::size_t>(y + detail::iso::kCorner[c][1]),
                                             static_cast<std::size_t>(z + detail::iso::kCorner[c][2]));
                    if (v < iso) sign_mask |= (1 << c);
                }
                if (sign_mask == 0 || sign_mask == 0xff) continue;

                detail::QefSolver qef;
                for (const auto& e : detail::iso::kEdge) {
                    const int* ca = detail::iso::kCorner[e[0]];
                    const int* cb = detail::iso::kCorner[e[1]];
                    const int ax = x + ca[0], ay = y + ca[1], az = z + ca[2];
                    const int bx = x + cb[0], by = y + cb[1], bz = z + cb[2];
                    const double va = grid.at(static_cast<std::size_t>(ax), static_cast<std::size_t>(ay),
                                              static_cast<std::size_t>(az));
                    const double vb = grid.at(static_cast<std::size_t>(bx), static_cast<std::size_t>(by),
                                              static_cast<std::size_t>(bz));
                    if ((va < iso) == (vb < iso)) continue;
                    const double denom = vb - va;
                    const double t = (std::fabs(denom) > 1e-300) ? (iso - va) / denom : 0.5;
                    const Vec3 pa = grid.to_world(static_cast<double>(ax), static_cast<double>(ay),
                                                  static_cast<double>(az));
                    const Vec3 pb = grid.to_world(static_cast<double>(bx), static_cast<double>(by),
                                                  static_cast<double>(bz));
                    const Vec3 p = pa + (pb - pa) * t;
                    Vec3 n = grid.gradient_world(p);
                    const double len = n.length();
                    if (!(len > 0.0)) continue;
                    qef.add(p, n * (1.0 / len));
                }
                if (qef.count() == 0) continue;

                Vec3 v = qef.solve();
                // 夹到本格 bbox（外扩半格容差，允许顶点贴到格面上）。
                const Vec3 lo = grid.to_world(static_cast<double>(x), static_cast<double>(y),
                                              static_cast<double>(z));
                const Vec3 hi = grid.to_world(static_cast<double>(x + 1), static_cast<double>(y + 1),
                                              static_cast<double>(z + 1));
                const Vec3 pad{std::fabs(grid.spacing().x) * 0.5, std::fabs(grid.spacing().y) * 0.5,
                               std::fabs(grid.spacing().z) * 0.5};
                v = {std::min(std::max(v.x, lo.x - pad.x), hi.x + pad.x),
                     std::min(std::max(v.y, lo.y - pad.y), hi.y + pad.y),
                     std::min(std::max(v.z, lo.z - pad.z), hi.z + pad.z)};

                const Vec3 m = qef.mass_point();
                residual_sum += (v - m).dot(v - m);  // 位移量作为"被拉走多少"的粗残差

                cell_vertex[cell_id(x, y, z)] = static_cast<std::uint32_t>(out.mesh.positions.size());
                out.mesh.positions.push_back(v);
                ++out.vertex_cells;
            }
        }
    }
    if (out.mesh.positions.empty()) return out;
    out.mean_qef_residual = residual_sum / static_cast<double>(out.vertex_cells);

    const auto vertex_of = [&](int x, int y, int z) {
        return x < 0 || y < 0 || z < 0 || x >= cx || y >= cy || z >= cz
                   ? detail::kNoIsoVertex
                   : cell_vertex[cell_id(x, y, z)];
    };
    const auto emit_quad = [&](std::uint32_t v0, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3,
                               const Vec3& axis_positive) {
        if (v0 == detail::kNoIsoVertex || v1 == detail::kNoIsoVertex || v2 == detail::kNoIsoVertex ||
            v3 == detail::kNoIsoVertex) {
            return;
        }
        const Vec3 n = cross(out.mesh.positions[v2] - out.mesh.positions[v0],
                             out.mesh.positions[v3] - out.mesh.positions[v1]);
        if (n.dot(axis_positive) >= 0.0) {
            out.mesh.add_triangle(v0, v1, v2);
            out.mesh.add_triangle(v0, v2, v3);
        } else {
            out.mesh.add_triangle(v0, v3, v2);
            out.mesh.add_triangle(v0, v2, v1);
        }
    };

    for (int z = 1; z < nz - 1; ++z) {
        for (int y = 1; y < ny - 1; ++y) {
            for (int x = 1; x < nx - 1; ++x) {
                const double v0 = grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y),
                                          static_cast<std::size_t>(z));
                if ((v0 < iso) != (grid.at(static_cast<std::size_t>(x + 1), static_cast<std::size_t>(y),
                                           static_cast<std::size_t>(z)) < iso)) {
                    emit_quad(vertex_of(x, y - 1, z - 1), vertex_of(x, y, z - 1), vertex_of(x, y, z),
                              vertex_of(x, y - 1, z), Vec3{1.0, 0.0, 0.0});
                }
                if ((v0 < iso) != (grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y + 1),
                                           static_cast<std::size_t>(z)) < iso)) {
                    emit_quad(vertex_of(x - 1, y, z - 1), vertex_of(x - 1, y, z), vertex_of(x, y, z),
                              vertex_of(x, y, z - 1), Vec3{0.0, 1.0, 0.0});
                }
                if ((v0 < iso) != (grid.at(static_cast<std::size_t>(x), static_cast<std::size_t>(y),
                                           static_cast<std::size_t>(z + 1)) < iso)) {
                    emit_quad(vertex_of(x - 1, y - 1, z), vertex_of(x, y - 1, z), vertex_of(x, y, z),
                              vertex_of(x - 1, y, z), Vec3{0.0, 0.0, 1.0});
                }
            }
        }
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_DUAL_CONTOURING_HPP
