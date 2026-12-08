#pragma once
// data/sort_search/sort.hpp —— 排序。
//
// 规范来源：data_layer_conventions v5.0
//   §29.1  排序必然产生新顺序 → 返回 own 数组（不改原数组）
//   §29.2  稳定性：argsort 用稳定排序，保证并列元素保持原相对顺序（图表去重依赖）
//   §29.3  排序是 O(n log n)，不接受 NaN 以外的非法输入；NaN 排在末尾

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

/// NaN 最大（排到末尾），其余按值比较。
template <class T>
[[nodiscard]] constexpr bool sort_less(const T& x, const T& y) noexcept {
    if constexpr (std::is_floating_point_v<T>) {
        const bool nx = std::isnan(x);
        const bool ny = std::isnan(y);
        if (nx || ny) {
            return !nx && ny;
        }
    }
    return x < y;
}

}  // namespace detail

/// 展平后升序排序，返回一维新数组。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> sort_flat(const DataArray<T, Rank>& a) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{a.size()});
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) { dst[flat] = src[off]; });
    std::stable_sort(dst, dst + out.size(), [](const T& x, const T& y) { return detail::sort_less(x, y); });
    return out;
}

/// 稳定 argsort：返回把 a 升序排好的下标序列。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<i64, 1> argsort(const DataArray<T, Rank>& a) {
    const std::size_t n = a.size();
    std::vector<i64> idx(n);
    std::iota(idx.begin(), idx.end(), i64{0});
    std::vector<T> buf(n);
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) { buf[flat] = src[off]; });
    std::stable_sort(idx.begin(), idx.end(),
                     [&buf](i64 x, i64 y) { return detail::sort_less(buf[static_cast<std::size_t>(x)],
                                                                      buf[static_cast<std::size_t>(y)]); });
    DataArray<i64, 1> out = DataArray<i64, 1>::create(Shape<1>{n});
    if (n != 0) {
        i64* dst = out.mutable_data();
        for (std::size_t i = 0; i < n; ++i) {
            dst[i] = idx[i];
        }
    }
    return out;
}

/// 沿 axis 排序（每一条轴向切片独立排序），形状不变。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> sort(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t ain = a.stride()[axis];
    const std::ptrdiff_t aout = out.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    const Shape<Rank> before = detail::axis_shape(a.shape(), axis);
    const Stride<Rank> sin = detail::axis_stride(a.stride(), axis);
    const Stride<Rank> sout = detail::axis_stride(out.stride(), axis);

    std::vector<T> line(n);
    detail::for_each_cursor2(before, sin, sout, [&](std::size_t, std::ptrdiff_t oi, std::ptrdiff_t oo) {
        for (std::size_t k = 0; k < n; ++k) {
            line[k] = src[oi + ain * static_cast<std::ptrdiff_t>(k)];
        }
        std::stable_sort(line.begin(), line.end(), [](const T& x, const T& y) { return detail::sort_less(x, y); });
        for (std::size_t k = 0; k < n; ++k) {
            dst[oo + aout * static_cast<std::ptrdiff_t>(k)] = line[k];
        }
    });
    return out;
}

}  // namespace termchart::data
