// morton.hpp —— Z-order 编码与空间排序（header-only）
//
// 用途：把 3D 点按 Morton 码排序后，空间相邻的点在内存里也相邻，逐点遍历的
// 缓存命中率显著上升（体素/点云的通用加速手段）。**只做编码与排序**，不做
// 树结构——树在 morton 序上用"公共前缀分块"即可，见 `bbox_tree.hpp` 的构建。
//
// 位宽：3D 每轴 21 位（总 63 位，塞进 uint64_t）；2D 每轴 32 位（uint64_t）。
#ifndef TERMCHART_MATH_SPATIAL3D_MORTON_HPP
#define TERMCHART_MATH_SPATIAL3D_MORTON_HPP

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

// 3D：把 21 位三轴交错成 63 位。
[[nodiscard]] constexpr std::uint64_t morton_encode3(std::uint32_t x, std::uint32_t y,
                                                     std::uint32_t z) noexcept {
    // 每个 32 位值先把低位散开到 3 位间隔（经典 "magic bits" 展开）。
    auto spread = [](std::uint64_t v) constexpr {
        v &= 0x1fffff;  // 只保留 21 位
        v = (v | (v << 32)) & 0x1f00000000ffffULL;
        v = (v | (v << 16)) & 0x1f0000ff0000ffULL;
        v = (v | (v << 8)) & 0x100f00f00f00f00fULL;
        v = (v | (v << 4)) & 0x10c30c30c30c30c3ULL;
        v = (v | (v << 2)) & 0x1249249249249249ULL;
        return v;
    };
    return spread(x) | (spread(y) << 1) | (spread(z) << 2);
}

// 3D 解码：把编码值拆回三轴（低 21 位有效）。
inline void morton_decode3(std::uint64_t code, std::uint32_t& x, std::uint32_t& y,
                           std::uint32_t& z) noexcept {
    auto compact = [](std::uint64_t v) {
        v &= 0x1249249249249249ULL;
        v = (v | (v >> 2)) & 0x10c30c30c30c30c3ULL;
        v = (v | (v >> 4)) & 0x100f00f00f00f00fULL;
        v = (v | (v >> 8)) & 0x1f0000ff0000ffULL;
        v = (v | (v >> 16)) & 0x1f00000000ffffULL;
        v = (v | (v >> 32)) & 0x1fffffULL;
        return static_cast<std::uint32_t>(v);
    };
    x = compact(code);
    y = compact(code >> 1);
    z = compact(code >> 2);
}

// 2D：两轴各 32 位交错。
[[nodiscard]] constexpr std::uint64_t morton_encode2(std::uint32_t x, std::uint32_t y) noexcept {
    auto spread = [](std::uint64_t v) constexpr {
        v &= 0xffffffffULL;
        v = (v | (v << 16)) & 0x0000ffff0000ffffULL;
        v = (v | (v << 8)) & 0x00ff00ff00ff00ffULL;
        v = (v | (v << 4)) & 0x0f0f0f0f0f0f0f0fULL;
        v = (v | (v << 2)) & 0x3333333333333333ULL;
        v = (v | (v << 1)) & 0x5555555555555555ULL;
        return v;
    };
    return spread(x) | (spread(y) << 1);
}

// 把包围盒内的连续坐标量化到 [0, 2^bits) 再编码——量化步长 = extent / 2^bits。
[[nodiscard]] inline std::uint64_t quantized_morton(const Vec3& p, const Vec3& lo, const Vec3& hi,
                                                    int bits = 21) noexcept {
    const int b = std::clamp(bits, 1, 21);
    const std::uint32_t max_v = (1u << static_cast<unsigned>(b)) - 1u;
    auto quant = [max_v](double v, double l, double h) {
        const double span = h - l;
        const double t = span > 1e-15 ? (v - l) / span : 0.0;
        const double clamped = std::clamp(t, 0.0, 1.0);
        return static_cast<std::uint32_t>(clamped * static_cast<double>(max_v) + 0.5);
    };
    return morton_encode3(quant(p.x, lo.x, hi.x), quant(p.y, lo.y, hi.y), quant(p.z, lo.z, hi.z));
}

// 按 Morton 码排序索引（返回下标序列，不搬运原数组）。
[[nodiscard]] inline std::vector<std::uint32_t> morton_order(std::span<const Vec3> points,
                                                             const Vec3& lo, const Vec3& hi,
                                                             int bits = 21) {
    std::vector<std::pair<std::uint64_t, std::uint32_t>> keyed;
    keyed.reserve(points.size());
    for (std::uint32_t i = 0; i < points.size(); ++i) {
        keyed.emplace_back(quantized_morton(points[i], lo, hi, bits), i);
    }
    std::sort(keyed.begin(), keyed.end());
    std::vector<std::uint32_t> order;
    order.reserve(keyed.size());
    for (const auto& [code, idx] : keyed) {
        (void)code;
        order.push_back(idx);
    }
    return order;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MORTON_HPP
