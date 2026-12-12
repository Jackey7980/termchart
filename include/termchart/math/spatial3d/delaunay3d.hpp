// delaunay3d.hpp —— 3D Delaunay 四面体化（Bowyer-Watson，header-only）
//
// 流程与其他实现一致：先造一个包住所有点的"超四面体"，逐点插入——删掉所有
// 外接球包含该点的四面体，把剩下的洞用该点与边界三角形重新缝合，最后删掉
// 含超四面体顶点的单元。
// 退化：四点共面/外接球半径异常大时该单元会被判为"不坏"而保留，因此极端共面
// 输入的结果可能含有非 Delaunay 的薄片——这是 Bowyer-Watson 的已知弱点，
// 本库不做精确谓词，调用方对共面点云应先抖动。
#ifndef TERMCHART_MATH_SPATIAL3D_DELAUNAY3D_HPP
#define TERMCHART_MATH_SPATIAL3D_DELAUNAY3D_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct Delaunay3D {
    std::vector<Vec3> points;                  // 输入点（原样，含未被使用的）
    std::vector<std::array<std::uint32_t, 4>> tets;
    std::vector<Vec3> circumcenters;           // 与 tets 一一对应
    [[nodiscard]] std::size_t tet_count() const noexcept { return tets.size(); }

    // 四面体表面（每个四面体 4 个三角面），便于直接渲染。
    [[nodiscard]] Mesh3 to_mesh() const {
        Mesh3 m;
        m.positions = points;
        for (const auto& t : tets) {
            m.add_triangle(t[0], t[1], t[2]);
            m.add_triangle(t[0], t[1], t[3]);
            m.add_triangle(t[0], t[2], t[3]);
            m.add_triangle(t[1], t[2], t[3]);
        }
        return m;
    }
};

namespace detail {

// 四面体外接球心：解 (c − p0)·(pi − p0) = |pi − p0|²/2（i=1,2,3）的 3×3 线性方程。
[[nodiscard]] inline bool circumsphere(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& center,
                                       double& radius2) noexcept {
    const Vec3 row0 = b - a;
    const Vec3 row1 = c - a;
    const Vec3 row2 = d - a;
    const double r0 = row0.dot(row0) * 0.5;
    const double r1 = row1.dot(row1) * 0.5;
    const double r2 = row2.dot(row2) * 0.5;
    // 行列式（拉普拉斯展开）。
    const double det = row0.x * (row1.y * row2.z - row1.z * row2.y) -
                       row0.y * (row1.x * row2.z - row1.z * row2.x) +
                       row0.z * (row1.x * row2.y - row1.y * row2.x);
    if (std::fabs(det) < 1e-14) return false;
    // 克拉默法则：三列分别替换。
    const double detx = r0 * (row1.y * row2.z - row1.z * row2.y) -
                        row0.y * (r1 * row2.z - row1.z * r2) +
                        row0.z * (r1 * row2.y - row1.y * r2);
    const double dety = row0.x * (r1 * row2.z - row1.z * r2) -
                        r0 * (row1.x * row2.z - row1.z * row2.x) +
                        row0.z * (row1.x * r2 - r1 * row2.x);
    const double detz = row0.x * (row1.y * r2 - r1 * row2.y) -
                        row0.y * (row1.x * r2 - r1 * row2.x) +
                        r0 * (row1.x * row2.y - row1.y * row2.x);
    const Vec3 rel{detx / det, dety / det, detz / det};
    center = a + rel;
    radius2 = rel.dot(rel);
    return std::isfinite(radius2);
}

}  // namespace detail

[[nodiscard]] inline Delaunay3D delaunay_tetrahedralize(const std::vector<Vec3>& input) {
    Delaunay3D out;
    out.points = input;
    const std::uint32_t n = static_cast<std::uint32_t>(input.size());
    if (n < 4) return out;

    // 包围盒 → 超四面体（顶点索引 n..n+3）。
    Vec3 lo = input[0];
    Vec3 hi = input[0];
    for (const auto& p : input) {
        lo.x = std::fmin(lo.x, p.x);
        lo.y = std::fmin(lo.y, p.y);
        lo.z = std::fmin(lo.z, p.z);
        hi.x = std::fmax(hi.x, p.x);
        hi.y = std::fmax(hi.y, p.y);
        hi.z = std::fmax(hi.z, p.z);
    }
    const Vec3 c = (lo + hi) * 0.5;
    const double r = std::fmax((hi - lo).length(), 1e-6) * 20.0;

    std::vector<Vec3> pts = input;
    pts.push_back(c + Vec3{3.0 * r, 0.0, 0.0});
    pts.push_back(c + Vec3{-r, 2.0 * r, 0.0});
    pts.push_back(c + Vec3{-r, -2.0 * r, 0.5 * r});
    pts.push_back(c + Vec3{-r, 0.0, -3.0 * r});

    struct Cell {
        std::array<std::uint32_t, 4> v;
        Vec3 center;
        double r2 = 0.0;
    };
    std::vector<Cell> cells;
    {
        Cell first{{n, n + 1, n + 2, n + 3}, {}, 0.0};
        if (!detail::circumsphere(pts[n], pts[n + 1], pts[n + 2], pts[n + 3], first.center, first.r2)) return out;
        cells.push_back(first);
    }

    for (std::uint32_t pi = 0; pi < n; ++pi) {
        // 1. 收集"坏"单元格（点在它的外接球内）。
        std::vector<std::uint32_t> bad;
        for (std::uint32_t i = 0; i < cells.size(); ++i) {
            const Vec3 d = pts[pi] - cells[i].center;
            if (d.dot(d) < cells[i].r2 * (1.0 + 1e-12)) bad.push_back(i);
        }
        if (bad.empty()) continue;

        // 2. 边界三角形：只被一个坏单元用到的面。用"无向面 + 计数"。
        struct FaceKey {
            std::uint32_t a, b, cc;
        };
        std::vector<FaceKey> boundary;
        std::vector<int> used(bad.size(), 0);
        auto push_face = [&](std::uint32_t x, std::uint32_t y, std::uint32_t z) {
            std::array<std::uint32_t, 3> s{x, y, z};
            std::sort(s.begin(), s.end());
            FaceKey key{s[0], s[1], s[2]};
            for (std::size_t k = 0; k < boundary.size(); ++k) {
                if (boundary[k].a == key.a && boundary[k].b == key.b && boundary[k].cc == key.cc) {
                    boundary.erase(boundary.begin() + static_cast<std::ptrdiff_t>(k));
                    return;  // 第二次出现 → 内部面，不再是边界
                }
            }
            boundary.push_back(key);
        };
        for (std::uint32_t bi : bad) {
            const auto& t = cells[bi].v;
            push_face(t[0], t[1], t[2]);
            push_face(t[0], t[1], t[3]);
            push_face(t[0], t[2], t[3]);
            push_face(t[1], t[2], t[3]);
        }
        (void)used;

        // 3. 删坏单元（保留好的），4. 边界面 + 新点建单元。
        std::vector<Cell> kept;
        kept.reserve(cells.size());
        std::vector<bool> is_bad(cells.size(), false);
        for (std::uint32_t bi : bad) is_bad[bi] = true;
        for (std::uint32_t i = 0; i < cells.size(); ++i) {
            if (!is_bad[i]) kept.push_back(cells[i]);
        }
        cells = std::move(kept);

        for (const auto& f : boundary) {
            Cell cell{{f.a, f.b, f.cc, pi}, {}, 0.0};
            if (!detail::circumsphere(pts[cell.v[0]], pts[cell.v[1]], pts[cell.v[2]], pts[cell.v[3]], cell.center,
                                      cell.r2)) {
                continue;  // 共面，跳过
            }
            cells.push_back(cell);
        }
    }

    // 5. 丢掉含超四面体顶点的单元。
    for (const auto& cell : cells) {
        bool has_super = false;
        for (std::uint32_t v : cell.v) {
            if (v >= n) has_super = true;
        }
        if (has_super) continue;
        out.tets.push_back(cell.v);
        out.circumcenters.push_back(cell.center);
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_DELAUNAY3D_HPP
