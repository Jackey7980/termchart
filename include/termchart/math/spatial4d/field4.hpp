// field4.hpp —— 4D 标量场视图（span + 4 维尺寸 + 轴序），header-only

//
// 刻意分成"视图 / 拥有"两种类型，理由和 media/image 一致：
//   - Field4 只持 std::span<const double>，可零拷贝指向别人的缓冲区（体数据往往
//     来自文件映射或解码器，不该被复制一遍），也进得了 constexpr 之外的热路径；
//   - Field4Values 拥有 std::vector<double>，由 field4_ops 的算子返回。
//
// 轴序 axis_order：axis_order[a] 越小表示轴 a 在内存里越靠外（变化越慢），
// 默认 {0,1,2,3} 就是行主序（轴 3 最快）。strides 由它推出来，所以同一份缓冲区
// 可以按不同轴序解释，不用重排数据。
//
// 物理坐标与索引：index_of(p) = (p − origin) / spacing。sample() 用四线性并**钳制**
// 到边界（体数据的常规语义：视口外的查询取最近边缘值，而不是 0 或 NaN）。
#ifndef TERMCHART_MATH_SPATIAL4D_FIELD4_HPP
#define TERMCHART_MATH_SPATIAL4D_FIELD4_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

/// 由尺寸与轴序推 strides（轴序值大的轴更快，步长更小）。
[[nodiscard]] inline std::array<std::size_t, 4> field4_strides(
    const std::array<std::size_t, 4>& dims, const std::array<int, 4>& axis_order) noexcept {
    std::array<int, 4> order{0, 1, 2, 3};
    std::sort(order.begin(), order.end(), [&axis_order](std::size_t a, std::size_t b) {
        return axis_order[a] > axis_order[b];
    });
    std::array<std::size_t, 4> strides{};
    std::size_t acc = 1;
    for (int axis : order) {
        strides[static_cast<std::size_t>(axis)] = acc;
        acc *= dims[static_cast<std::size_t>(axis)];
    }
    return strides;
}

/// 非拥有视图。
struct Field4 {
    std::span<const double> values{};
    std::array<std::size_t, 4> dims{1, 1, 1, 1};
    std::array<std::size_t, 4> strides{1, 1, 1, 1};
    std::array<double, 4> origin{0.0, 0.0, 0.0, 0.0};
    std::array<double, 4> spacing{1.0, 1.0, 1.0, 1.0};
    std::array<int, 4> axis_order{0, 1, 2, 3};

    [[nodiscard]] std::size_t size() const noexcept {
        return dims[0] * dims[1] * dims[2] * dims[3];
    }

    [[nodiscard]] bool ok() const noexcept {
        if (size() == 0 || values.size() < size()) return false;
        for (std::size_t axis = 0; axis < 4; ++axis) {
            if (dims[axis] == 0) return false;
            if (!(spacing[axis] > 0.0)) return false;
        }
        return true;
    }

    [[nodiscard]] std::size_t index(std::size_t i, std::size_t j, std::size_t k,
                                    std::size_t l) const noexcept {
        return i * strides[0] + j * strides[1] + k * strides[2] + l * strides[3];
    }

    [[nodiscard]] double at(std::size_t i, std::size_t j, std::size_t k,
                            std::size_t l) const noexcept {
        return values[index(i, j, k, l)];
    }

    /// 物理坐标 → 索引空间（不做钳制，调用方需要时自己 clamp）。
    [[nodiscard]] std::array<double, 4> index_of(const Vec4& p) const noexcept {
        std::array<double, 4> out{};
        for (std::size_t axis = 0; axis < 4; ++axis) {
            out[axis] = (p[axis] - origin[axis]) / spacing[axis];
        }
        return out;
    }

    /// 四线性采样，越界钳制到边界。
    [[nodiscard]] double sample(const Vec4& p) const noexcept {
        if (!ok()) return 0.0;
        std::array<std::size_t, 4> i0{};
        std::array<std::size_t, 4> i1{};
        std::array<double, 4> t{};
        const std::array<double, 4> grid = index_of(p);
        for (std::size_t axis = 0; axis < 4; ++axis) {
            const double last = static_cast<double>(dims[axis] - 1);
            const double c = std::clamp(grid[axis], 0.0, last);
            const double base = std::floor(c);
            i0[axis] = static_cast<std::size_t>(base);
            i1[axis] = std::min(i0[axis] + 1, dims[axis] - 1);
            t[axis] = c - base;
        }
        double acc = 0.0;
        for (int corner = 0; corner < 16; ++corner) {
            const std::size_t i = (corner & 1) ? i1[0] : i0[0];
            const std::size_t j = (corner & 2) ? i1[1] : i0[1];
            const std::size_t k = (corner & 4) ? i1[2] : i0[2];
            const std::size_t l = (corner & 8) ? i1[3] : i0[3];
            double weight = 1.0;
            weight *= ((corner & 1) ? t[0] : (1.0 - t[0]));
            weight *= ((corner & 2) ? t[1] : (1.0 - t[1]));
            weight *= ((corner & 4) ? t[2] : (1.0 - t[2]));
            weight *= ((corner & 8) ? t[3] : (1.0 - t[3]));
            acc += weight * at(i, j, k, l);
        }
        return acc;
    }

    /// 梯度（对物理坐标），中心差分；边界由 sample 的钳制退化为单侧。
    [[nodiscard]] Vec4 gradient(const Vec4& p) const noexcept {
        Vec4 out{};
        for (std::size_t axis = 0; axis < 4; ++axis) {
            Vec4 lo = p;
            Vec4 hi = p;
            lo[axis] -= spacing[axis] * 0.5;
            hi[axis] += spacing[axis] * 0.5;
            out[axis] = (sample(hi) - sample(lo)) / spacing[axis];
        }
        return out;
    }
};

[[nodiscard]] inline Field4 make_field4(std::span<const double> values,
                                        const std::array<std::size_t, 4>& dims,
                                        const std::array<double, 4>& origin = {},
                                        const std::array<double, 4>& spacing = {1.0, 1.0, 1.0, 1.0},
                                        const std::array<int, 4>& axis_order = {0, 1, 2, 3}) {
    Field4 field;
    field.values = values;
    field.dims = dims;
    field.axis_order = axis_order;
    field.strides = field4_strides(dims, axis_order);
    field.origin = origin;
    field.spacing = spacing;
    return field;
}

/// 拥有数据的版本（field4_ops 的返回值）。
struct Field4Values {
    std::array<std::size_t, 4> dims{1, 1, 1, 1};
    std::array<std::size_t, 4> strides{1, 1, 1, 1};
    std::array<double, 4> origin{0.0, 0.0, 0.0, 0.0};
    std::array<double, 4> spacing{1.0, 1.0, 1.0, 1.0};
    std::array<int, 4> axis_order{0, 1, 2, 3};
    std::vector<double> data;

    [[nodiscard]] bool ok() const noexcept {
        return data.size() == dims[0] * dims[1] * dims[2] * dims[3];
    }

    [[nodiscard]] Field4 view() const noexcept {
        return make_field4(std::span<const double>(data.data(), data.size()), dims, origin,
                           spacing, axis_order);
    }

    [[nodiscard]] double& at(std::size_t i, std::size_t j, std::size_t k,
                             std::size_t l) noexcept {
        return data[i * strides[0] + j * strides[1] + k * strides[2] + l * strides[3]];
    }

    [[nodiscard]] double at(std::size_t i, std::size_t j, std::size_t k,
                            std::size_t l) const noexcept {
        return data[i * strides[0] + j * strides[1] + k * strides[2] + l * strides[3]];
    }
};

[[nodiscard]] inline Field4Values make_field4_values(const std::array<std::size_t, 4>& dims,
                                                     const std::array<double, 4>& origin = {},
                                                     const std::array<double, 4>& spacing = {
                                                         1.0, 1.0, 1.0, 1.0},
                                                     double fill = 0.0,
                                                     const std::array<int, 4>& axis_order = {
                                                         0, 1, 2, 3}) {
    Field4Values out;
    out.dims = dims;
    out.axis_order = axis_order;
    out.strides = field4_strides(dims, axis_order);
    out.origin = origin;
    out.spacing = spacing;
    out.data.assign(dims[0] * dims[1] * dims[2] * dims[3], fill);
    return out;
}

/// 四维向量场视图：四个分量各自是一份标量场视图（同一套网格几何）。
struct Field4Vector {
    std::array<Field4, 4> components{};

    [[nodiscard]] bool ok() const noexcept {
        for (const Field4& component : components) {
            if (!component.ok()) return false;
        }
        return true;
    }

    [[nodiscard]] Vec4 at(std::size_t i, std::size_t j, std::size_t k,
                          std::size_t l) const noexcept {
        Vec4 out{};
        for (std::size_t c = 0; c < 4; ++c) out[c] = components[c].at(i, j, k, l);
        return out;
    }

    [[nodiscard]] Vec4 sample(const Vec4& p) const noexcept {
        Vec4 out{};
        for (std::size_t c = 0; c < 4; ++c) out[c] = components[c].sample(p);
        return out;
    }
};

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_FIELD4_HPP
