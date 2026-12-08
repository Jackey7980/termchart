#pragma once
// data/transform/roll.hpp —— 循环移位。
//
// 规范来源：data_layer_conventions v5.0
//   §34.12  roll 为循环（首尾相接），负移位向相反方向
//   §34.13  结果必为 own 数组（顺序改变，无法用步长表达）

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"
#include "termchart/data/ops/reduce.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

[[nodiscard]] inline std::size_t wrap_shift(i64 shift, std::size_t n) noexcept {
    if (n == 0) {
        return 0;
    }
    const i64 m = static_cast<i64>(n);
    i64 s = shift % m;
    if (s < 0) {
        s += m;
    }
    return static_cast<std::size_t>(s);
}

}  // namespace detail

/// 扁平循环移位（正数向右）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> roll(const DataArray<T, Rank>& a, i64 shift) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    if (n == 0) {
        return out;
    }
    const std::size_t s = detail::wrap_shift(shift, n);
    T* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        dst[(i + s) % n] = src[i];
    }
    return out;
}

/// 沿指定轴循环移位。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank>> roll(const DataArray<T, Rank>& a, i64 shift, std::size_t axis) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::size_t s = detail::wrap_shift(shift, n);
    const std::ptrdiff_t ain = a.stride()[axis];
    const std::ptrdiff_t aout = out.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> sin = detail::axis_stride(a.stride(), axis);
    const Stride<Rank - 1> sout = detail::axis_stride(out.stride(), axis);
    detail::for_each_cursor2(oshape, sin, sout, [&](std::size_t, std::ptrdiff_t oi, std::ptrdiff_t oo) {
        for (std::size_t k = 0; k < n; ++k) {
            const std::size_t to = (k + s) % n;
            dst[oo + aout * static_cast<std::ptrdiff_t>(to)] = src[oi + ain * static_cast<std::ptrdiff_t>(k)];
        }
    });
    return out;
}

}  // namespace termchart::data
