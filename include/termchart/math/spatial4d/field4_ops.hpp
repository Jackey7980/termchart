// field4_ops.hpp —— 4D 场的逐点算子、微分算子、沿轴归约与重采样，header-only

//
// 约定：
//   - 所有算子都返回**拥有数据**的 Field4Values（或 Field4MultiValues），不就地改输入；
//     输入是视图，改它等于改调用方的缓冲区，不符合"算子"的语义。
//   - 网格不匹配（dims 不同）直接返回 ok()==false 的空结果，不猜、不广播。
//   - 微分全部在**网格索引**上做中心差分，边界退化为单侧；导数值再除以 spacing，
//     所以结果是对物理坐标的导数（量纲正确）。
//   - 4D 旋度是 2-形式，有 6 个独立分量，顺序固定为
//     (01, 02, 03, 12, 13, 23)，即 components[c] = ∂i·v[j] − ∂j·v[i]。
//   - 重采样保持物理范围不变（origin 与最外端不动），new_dims 只改采样密度。
#ifndef TERMCHART_MATH_SPATIAL4D_FIELD4_OPS_HPP
#define TERMCHART_MATH_SPATIAL4D_FIELD4_OPS_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/spatial4d/field4.hpp"
#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

/// 多分量场（向量场 4 分量 / 2-形式 6 分量）的拥有版本。
struct Field4MultiValues {
    std::array<std::size_t, 4> dims{1, 1, 1, 1};
    std::array<std::size_t, 4> strides{1, 1, 1, 1};
    std::array<double, 4> origin{0.0, 0.0, 0.0, 0.0};
    std::array<double, 4> spacing{1.0, 1.0, 1.0, 1.0};
    std::array<int, 4> axis_order{0, 1, 2, 3};
    std::vector<std::vector<double>> components;

    [[nodiscard]] bool ok() const noexcept {
        const std::size_t total = dims[0] * dims[1] * dims[2] * dims[3];
        if (components.empty()) return false;
        for (const auto& component : components) {
            if (component.size() != total) return false;
        }
        return true;
    }

    [[nodiscard]] Field4 component(std::size_t c) const noexcept {
        return make_field4(std::span<const double>(components[c].data(), components[c].size()),
                           dims, origin, spacing, axis_order);
    }
};

/// 4D 旋度分量的轴对顺序，与 curl 的输出顺序一一对应。
inline constexpr int kCurl4Pair[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};

enum class Field4Reduce { sum, mean, minimum, maximum };

namespace detail {

[[nodiscard]] inline bool same_lattice(const Field4& a, const Field4& b) noexcept {
    return a.dims == b.dims && a.ok() && b.ok();
}

[[nodiscard]] inline Field4Values blank_like(const Field4& prototype) noexcept {
    return make_field4_values(prototype.dims, prototype.origin, prototype.spacing, 0.0,
                              prototype.axis_order);
}

}  // namespace detail

/// 逐点映射。
template <typename Fn>
[[nodiscard]] Field4Values field4_map(const Field4& field, Fn&& fn) {
    Field4Values out = detail::blank_like(field);
    if (!field.ok()) {
        out.data.clear();
        return out;
    }
    for (std::size_t i = 0; i < field.dims[0]; ++i) {
        for (std::size_t j = 0; j < field.dims[1]; ++j) {
            for (std::size_t k = 0; k < field.dims[2]; ++k) {
                for (std::size_t l = 0; l < field.dims[3]; ++l) {
                    out.at(i, j, k, l) = fn(field.at(i, j, k, l));
                }
            }
        }
    }
    return out;
}

/// 逐点二元运算（dims 必须一致）。
template <typename Fn>
[[nodiscard]] Field4Values field4_zip(const Field4& a, const Field4& b, Fn&& fn) {
    if (!detail::same_lattice(a, b)) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    Field4Values out = detail::blank_like(a);
    for (std::size_t i = 0; i < a.dims[0]; ++i) {
        for (std::size_t j = 0; j < a.dims[1]; ++j) {
            for (std::size_t k = 0; k < a.dims[2]; ++k) {
                for (std::size_t l = 0; l < a.dims[3]; ++l) {
                    out.at(i, j, k, l) = fn(a.at(i, j, k, l), b.at(i, j, k, l));
                }
            }
        }
    }
    return out;
}

[[nodiscard]] inline Field4Values field4_add(const Field4& a, const Field4& b) {
    return field4_zip(a, b, [](double x, double y) { return x + y; });
}

[[nodiscard]] inline Field4Values field4_sub(const Field4& a, const Field4& b) {
    return field4_zip(a, b, [](double x, double y) { return x - y; });
}

[[nodiscard]] inline Field4Values field4_mul(const Field4& a, const Field4& b) {
    return field4_zip(a, b, [](double x, double y) { return x * y; });
}

[[nodiscard]] inline Field4Values field4_scale(const Field4& field, double factor) {
    return field4_map(field, [factor](double v) { return v * factor; });
}

[[nodiscard]] inline Field4Values field4_clamp(const Field4& field, double lo, double hi) {
    return field4_map(field, [lo, hi](double v) { return std::clamp(v, lo, hi); });
}

/// 沿单个轴归约，结果的该轴尺寸变为 1。
[[nodiscard]] inline Field4Values field4_reduce_axis(const Field4& field, std::size_t axis,
                                                    Field4Reduce op = Field4Reduce::mean) {
    if (!field.ok() || axis > 3) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    std::array<std::size_t, 4> dims = field.dims;
    dims[axis] = 1;
    Field4Values out = make_field4_values(dims, field.origin, field.spacing, 0.0, field.axis_order);
    const std::size_t count = field.dims[axis];

    for (std::size_t i = 0; i < dims[0]; ++i) {
        for (std::size_t j = 0; j < dims[1]; ++j) {
            for (std::size_t k = 0; k < dims[2]; ++k) {
                for (std::size_t l = 0; l < dims[3]; ++l) {
                    std::size_t cursor[4] = {i, j, k, l};
                    double acc = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    for (std::size_t t = 1; t < count; ++t) {
                        cursor[axis] = t;
                        const double v = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                        switch (op) {
                            case Field4Reduce::sum:
                            case Field4Reduce::mean:
                                acc += v;
                                break;
                            case Field4Reduce::minimum:
                                acc = std::min(acc, v);
                                break;
                            case Field4Reduce::maximum:
                                acc = std::max(acc, v);
                                break;
                        }
                    }
                    if (op == Field4Reduce::mean) {
                        acc /= static_cast<double>(count);
                    }
                    out.at(i, j, k, l) = acc;
                }
            }
        }
    }
    return out;
}

/// 全网格归约成标量。
[[nodiscard]] inline double field4_reduce_all(const Field4& field, Field4Reduce op,
                                             double fallback = 0.0) {
    if (!field.ok()) return fallback;
    double acc = field.at(0, 0, 0, 0);
    std::size_t count = 0;
    for (std::size_t i = 0; i < field.dims[0]; ++i) {
        for (std::size_t j = 0; j < field.dims[1]; ++j) {
            for (std::size_t k = 0; k < field.dims[2]; ++k) {
                for (std::size_t l = 0; l < field.dims[3]; ++l) {
                    const double v = field.at(i, j, k, l);
                    ++count;
                    switch (op) {
                        case Field4Reduce::sum:
                        case Field4Reduce::mean:
                            acc += v;
                            break;
                        case Field4Reduce::minimum:
                            acc = std::min(acc, v);
                            break;
                        case Field4Reduce::maximum:
                            acc = std::max(acc, v);
                            break;
                    }
                }
            }
        }
    }
    if (op == Field4Reduce::mean && count > 0) acc /= static_cast<double>(count);
    return acc;
}

/// 沿 axis 的偏导（物理坐标量纲），中心差分，边界单侧。
[[nodiscard]] inline Field4Values field4_derivative_axis(const Field4& field, std::size_t axis) {
    if (!field.ok() || axis > 3) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    Field4Values out = detail::blank_like(field);
    const std::size_t count = field.dims[axis];
    for (std::size_t i = 0; i < field.dims[0]; ++i) {
        for (std::size_t j = 0; j < field.dims[1]; ++j) {
            for (std::size_t k = 0; k < field.dims[2]; ++k) {
                for (std::size_t l = 0; l < field.dims[3]; ++l) {
                    std::size_t cursor[4] = {i, j, k, l};
                    const std::size_t here = cursor[axis];
                    const std::size_t lo = here == 0 ? here : here - 1;
                    const std::size_t hi = here + 1 >= count ? here : here + 1;
                    cursor[axis] = lo;
                    const double v_lo = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    cursor[axis] = hi;
                    const double v_hi = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    const double span = static_cast<double>(hi - lo) * field.spacing[axis];
                    out.at(i, j, k, l) = span > 0.0 ? (v_hi - v_lo) / span : 0.0;
                }
            }
        }
    }
    return out;
}

/// 梯度场（4 个分量，顺序与轴一致）。
[[nodiscard]] inline Field4MultiValues field4_gradient_field(const Field4& field) {
    Field4MultiValues out;
    if (!field.ok()) return out;
    out.dims = field.dims;
    out.strides = field.strides;
    out.origin = field.origin;
    out.spacing = field.spacing;
    out.axis_order = field.axis_order;
    out.components.resize(4);
    for (std::size_t axis = 0; axis < 4; ++axis) {
        out.components[axis] = field4_derivative_axis(field, axis).data;
    }
    return out;
}

/// 散度：Σ_a ∂_a v_a。
[[nodiscard]] inline Field4Values field4_divergence(const Field4Vector& field) {
    if (!field.ok()) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    Field4Values out = detail::blank_like(field.components[0]);
    for (std::size_t axis = 0; axis < 4; ++axis) {
        const Field4Values derivative = field4_derivative_axis(field.components[axis], axis);
        for (std::size_t t = 0; t < out.data.size(); ++t) out.data[t] += derivative.data[t];
    }
    return out;
}

/// 旋度：4D 里是 2-形式，6 个分量，顺序见 kCurl4Pair。
[[nodiscard]] inline Field4MultiValues field4_curl(const Field4Vector& field) {
    Field4MultiValues out;
    if (!field.ok()) return out;
    const Field4& first = field.components[0];
    out.dims = first.dims;
    out.strides = first.strides;
    out.origin = first.origin;
    out.spacing = first.spacing;
    out.axis_order = first.axis_order;
    out.components.resize(6);
    for (int pair = 0; pair < 6; ++pair) {
        const std::size_t i = static_cast<std::size_t>(kCurl4Pair[pair][0]);
        const std::size_t j = static_cast<std::size_t>(kCurl4Pair[pair][1]);
        const Field4Values di = field4_derivative_axis(field.components[j], i);
        const Field4Values dj = field4_derivative_axis(field.components[i], j);
        out.components[static_cast<std::size_t>(pair)].resize(di.data.size());
        for (std::size_t t = 0; t < di.data.size(); ++t) {
            out.components[static_cast<std::size_t>(pair)][t] = di.data[t] - dj.data[t];
        }
    }
    return out;
}

/// 沿 axis 的二阶偏导（物理坐标量纲），用**二阶差分**直接算。
/// 刻意不写成"对一阶导数场再求一次导"：那样边界上一阶导是单侧的，再差分一次
/// 会在次边界节点上引入 O(h) 误差（对二次场 f=Σx² 会看到 1.5 而不是 2）。
[[nodiscard]] inline Field4Values field4_second_derivative_axis(const Field4& field,
                                                              std::size_t axis) {
    if (!field.ok() || axis > 3) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    Field4Values out = detail::blank_like(field);
    const std::size_t count = field.dims[axis];
    if (count < 3) return out;  // 少于 3 个采样点没有二阶差分
    const double h2 = field.spacing[axis] * field.spacing[axis];
    for (std::size_t i = 0; i < field.dims[0]; ++i) {
        for (std::size_t j = 0; j < field.dims[1]; ++j) {
            for (std::size_t k = 0; k < field.dims[2]; ++k) {
                for (std::size_t l = 0; l < field.dims[3]; ++l) {
                    std::size_t cursor[4] = {i, j, k, l};
                    const std::size_t here = cursor[axis];
                    std::size_t a = here;
                    std::size_t b = here;
                    std::size_t c = here;
                    if (here == 0) {
                        a = 0;
                        b = 1;
                        c = 2;
                    } else if (here + 1 >= count) {
                        a = count - 3;
                        b = count - 2;
                        c = count - 1;
                    } else {
                        a = here - 1;
                        b = here;
                        c = here + 1;
                    }
                    cursor[axis] = a;
                    const double va = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    cursor[axis] = b;
                    const double vb = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    cursor[axis] = c;
                    const double vc = field.at(cursor[0], cursor[1], cursor[2], cursor[3]);
                    out.at(i, j, k, l) = (va - 2.0 * vb + vc) / h2;
                }
            }
        }
    }
    return out;
}

/// 拉普拉斯：Σ_a ∂²/∂x_a²。（对常值/线性场恒为 0，对 Σx² 恒为 8，是最好用的自检式子。）
[[nodiscard]] inline Field4Values field4_laplacian(const Field4& field) {
    if (!field.ok()) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    Field4Values out = detail::blank_like(field);
    for (std::size_t axis = 0; axis < 4; ++axis) {
        const Field4Values second = field4_second_derivative_axis(field, axis);
        for (std::size_t t = 0; t < out.data.size(); ++t) out.data[t] += second.data[t];
    }
    return out;
}

/// 重采样到新的采样密度（物理范围不变），四线性取值。
[[nodiscard]] inline Field4Values field4_resample(const Field4& field,
                                                 const std::array<std::size_t, 4>& new_dims) {
    if (!field.ok()) {
        Field4Values empty;
        empty.data.clear();
        return empty;
    }
    std::array<double, 4> spacing = field.spacing;
    for (std::size_t axis = 0; axis < 4; ++axis) {
        if (new_dims[axis] < 2 || field.dims[axis] < 2) continue;
        const double extent = static_cast<double>(field.dims[axis] - 1) * field.spacing[axis];
        spacing[axis] = extent / static_cast<double>(new_dims[axis] - 1);
    }
    Field4Values out =
        make_field4_values(new_dims, field.origin, spacing, 0.0, field.axis_order);
    for (std::size_t i = 0; i < new_dims[0]; ++i) {
        for (std::size_t j = 0; j < new_dims[1]; ++j) {
            for (std::size_t k = 0; k < new_dims[2]; ++k) {
                for (std::size_t l = 0; l < new_dims[3]; ++l) {
                    Vec4 p{};
                    const std::size_t cursor[4] = {i, j, k, l};
                    for (std::size_t axis = 0; axis < 4; ++axis) {
                        p[axis] = field.origin[axis] +
                                  static_cast<double>(cursor[axis]) * spacing[axis];
                    }
                    out.at(i, j, k, l) = field.sample(p);
                }
            }
        }
    }
    return out;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_FIELD4_OPS_HPP
