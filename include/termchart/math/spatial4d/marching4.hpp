// marching4.hpp —— 4D 等值面提取（逐 4-单形，输出 4D 三角网格），header-only

//
// 4D 标量场 f 的等值面 {f = iso} 是**三维**流形，嵌在 R⁴ 里，所以输出顶点是 Vec4、
// 面是三角形。做法是 3D 里 marching tetrahedra 的直译：
//   1. 每个超立方体单元按 Kuhn 分解切成 24 个 5-cell（4! = 24 种坐标递增顺序）；
//   2. 单个 5-cell 与超平面相交只有两种拓扑：1/4 分（切出一个四面体）与 2/3 分
//      （切出三角棱柱，再拆成 3 个四面体）；
//   3. 四面体拆成 4 个三角形。
//
// 交叉点按边线性插值，因此对**线性场**等值面是精确的（顶点值都精确落在 iso 上）。
// 相邻单元共享的交叉点会被重复输出（同 marching cubes 的朴素做法）：本文档层面
// 不焊接，需要时自行按坐标合并或交给 mesh 层。
//
// 朝向说明：4D 里三角形没有"内蕴法向"（法向是 1-余向量 ∇f，而三角形的两个切向量
// 只能把它确定到相差一个符号），所以没有"逆时针"可对齐；这里只保证**同一个 5-cell
// 内部用同一套绕序**，让相邻三角形的共享边方向相反（可焊接、可做半边结构）。
// 要按 ∇f 统一朝向的调用方请自行比较 ∇f 与叉积再决定是否交换两个顶点。
#ifndef TERMCHART_MATH_SPATIAL4D_MARCHING4_HPP
#define TERMCHART_MATH_SPATIAL4D_MARCHING4_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial4d/field4.hpp"
#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

struct Mesh4 {
    std::vector<Vec4> vertices;
    std::vector<std::uint32_t> indices;  // 每 3 个一组

    [[nodiscard]] std::size_t triangle_count() const noexcept { return indices.size() / 3; }
};

namespace detail {

constexpr std::uint32_t kNoVertex = 0xFFFFFFFFu;

/// 四面体的 4 个表面，全部用同一套绕序（见文件头朝向说明）。
inline void emit_tet(Mesh4& mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                     std::uint32_t d) {
    const std::uint32_t faces[4][3] = {{a, c, b}, {a, b, d}, {b, c, d}, {a, d, c}};
    for (const auto& face : faces) {
        mesh.indices.push_back(face[0]);
        mesh.indices.push_back(face[1]);
        mesh.indices.push_back(face[2]);
    }
}

/// 收尾：丢掉零面积三角形，再把不再被引用的顶点压掉。
/// 等值面**正好穿过格点**时，同一个格点在多条边上的插值结果会重合（t = 0 或 1），
/// 该 5-cell 里就会冒出面积严格为 0 的三角形——对下游（焊接/半边/法向）都是垃圾。
inline void finalize_mesh(Mesh4& mesh) {
    std::vector<std::uint32_t> kept;
    kept.reserve(mesh.indices.size());
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
        const Vec4& pa = mesh.vertices[mesh.indices[t]];
        const Vec4& pb = mesh.vertices[mesh.indices[t + 1]];
        const Vec4& pc = mesh.vertices[mesh.indices[t + 2]];
        const Vec4 ab = pb - pa;
        const Vec4 ac = pc - pa;
        const double ab2 = ab.dot(ab);
        const double ac2 = ac.dot(ac);
        const double scale = ab2 * ac2;
        const double gram = scale - ab.dot(ac) * ab.dot(ac);
        // gram / scale = sin²θ，只按相对量判退化，避免尺度影响
        if (!(scale > 0.0) || gram <= 1e-20 * scale) continue;
        kept.push_back(mesh.indices[t]);
        kept.push_back(mesh.indices[t + 1]);
        kept.push_back(mesh.indices[t + 2]);
    }
    if (kept.size() == mesh.indices.size()) return;
    mesh.indices.swap(kept);

    std::vector<std::uint32_t> remap(mesh.vertices.size(), kNoVertex);
    for (std::uint32_t index : mesh.indices) remap[index] = 0;
    std::vector<Vec4> vertices;
    vertices.reserve(mesh.indices.size());
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        if (remap[i] == kNoVertex) continue;
        remap[i] = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back(mesh.vertices[i]);
    }
    for (std::uint32_t& index : mesh.indices) index = remap[index];
    mesh.vertices.swap(vertices);
}

}  // namespace detail

/// 提取 {f = iso}。网格不足（任一维 < 2）时返回空网格。
[[nodiscard]] inline Mesh4 marching4(const Field4& field, double iso) {
    Mesh4 mesh;
    if (!field.ok()) return mesh;
    for (std::size_t axis = 0; axis < 4; ++axis) {
        if (field.dims[axis] < 2) return mesh;
    }

    // Kuhn 分解的 24 种坐标递增顺序
    std::array<std::array<int, 4>, 24> orders{};
    std::size_t order_count = 0;
    std::array<int, 4> perm{0, 1, 2, 3};
    do {
        orders[order_count++] = perm;
    } while (std::next_permutation(perm.begin(), perm.end()));

    // 5-cell 的 5 个角点（用 bitmask 表示相对偏移），由 permutation 现场生成
    auto corner_position = [&field](std::size_t i, std::size_t j, std::size_t k, std::size_t l,
                                    int mask) noexcept {
        const std::size_t base[4] = {i, j, k, l};
        Vec4 p{};
        for (std::size_t axis = 0; axis < 4; ++axis) {
            const double offset = static_cast<double>(base[axis] + ((mask >> axis) & 1));
            p[axis] = field.origin[axis] + offset * field.spacing[axis];
        }
        return p;
    };

    // 边上插值出交叉点，返回新顶点索引
    auto push_crossing = [&](double value_a, double value_b, const Vec4& pa,
                             const Vec4& pb) -> std::uint32_t {
        const double denominator = value_b - value_a;
        double t = std::abs(denominator) > 0.0 ? (iso - value_a) / denominator : 0.5;
        t = std::clamp(t, 0.0, 1.0);
        const std::uint32_t index = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(pa + (pb - pa) * t);
        return index;
    };

    for (std::size_t i = 0; i + 1 < field.dims[0]; ++i) {
        for (std::size_t j = 0; j + 1 < field.dims[1]; ++j) {
            for (std::size_t k = 0; k + 1 < field.dims[2]; ++k) {
                for (std::size_t l = 0; l + 1 < field.dims[3]; ++l) {
                    // 16 个角点的值与位置（位置按需算，值先取）
                    std::array<double, 16> value{};
                    std::array<Vec4, 16> position{};
                    bool any_inside = false;
                    bool any_outside = false;
                    for (int mask = 0; mask < 16; ++mask) {
                        value[static_cast<std::size_t>(mask)] = field.at(
                            i + static_cast<std::size_t>(mask & 1),
                            j + static_cast<std::size_t>((mask >> 1) & 1),
                            k + static_cast<std::size_t>((mask >> 2) & 1),
                            l + static_cast<std::size_t>((mask >> 3) & 1));
                        position[static_cast<std::size_t>(mask)] =
                            corner_position(i, j, k, l, mask);
                        if (value[static_cast<std::size_t>(mask)] < iso) any_inside = true;
                        else any_outside = true;
                    }
                    if (!any_inside || !any_outside) continue;  // 整个单元在等值面一侧

                    for (std::size_t o = 0; o < order_count; ++o) {
                        // 5-cell：从 0 号角点出发按 orders[o] 逐个坐标递增
                        std::array<int, 5> cell{};
                        cell[0] = 0;
                        int cursor = 0;
                        for (int step = 0; step < 4; ++step) {
                            cursor |= 1 << orders[o][static_cast<std::size_t>(step)];
                            cell[static_cast<std::size_t>(step + 1)] = cursor;
                        }
                        int inside[5] = {0, 0, 0, 0, 0};
                        int outside[5] = {0, 0, 0, 0, 0};
                        int inside_count = 0;
                        int outside_count = 0;
                        for (int c = 0; c < 5; ++c) {
                            if (value[static_cast<std::size_t>(cell[static_cast<std::size_t>(c)])] < iso) {
                                inside[inside_count++] = cell[static_cast<std::size_t>(c)];
                            } else {
                                outside[outside_count++] = cell[static_cast<std::size_t>(c)];
                            }
                        }
                        if (inside_count == 0 || outside_count == 0) continue;

                        if (inside_count == 1 || outside_count == 1) {
                            // 1/4 分：孤立顶点与其余 4 个顶点的连线都穿过等值面
                            const int lone = inside_count == 1 ? inside[0] : outside[0];
                            const int* others = inside_count == 1 ? outside : inside;
                            std::uint32_t tet[4]{};
                            for (int s = 0; s < 4; ++s) {
                                const std::size_t other = static_cast<std::size_t>(others[s]);
                                tet[static_cast<std::size_t>(s)] = push_crossing(
                                    value[static_cast<std::size_t>(lone)], value[other],
                                    position[static_cast<std::size_t>(lone)], position[other]);
                            }
                            detail::emit_tet(mesh, tet[0], tet[1], tet[2], tet[3]);
                        } else {
                            // 2/3 分：三角棱柱 → 3 个四面体
                            std::uint32_t low[3]{};
                            std::uint32_t high[3]{};
                            const std::size_t side_a = static_cast<std::size_t>(
                                inside_count == 2 ? inside[0] : outside[0]);
                            const std::size_t side_b = static_cast<std::size_t>(
                                inside_count == 2 ? inside[1] : outside[1]);
                            for (int s = 0; s < 3; ++s) {
                                const std::size_t other = static_cast<std::size_t>(
                                    inside_count == 2 ? outside[s] : inside[s]);
                                low[static_cast<std::size_t>(s)] =
                                    push_crossing(value[side_a], value[other],
                                                  position[side_a], position[other]);
                                high[static_cast<std::size_t>(s)] =
                                    push_crossing(value[side_b], value[other],
                                                  position[side_b], position[other]);
                            }
                            // 棱柱的"阶梯"三角化（对任意三角棱柱都成立）
                            detail::emit_tet(mesh, low[0], low[1], low[2], high[0]);
                            detail::emit_tet(mesh, low[1], low[2], high[0], high[1]);
                            detail::emit_tet(mesh, low[2], high[0], high[1], high[2]);
                        }
                    }
                }
            }
        }
    }
    detail::finalize_mesh(mesh);
    return mesh;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_MARCHING4_HPP
