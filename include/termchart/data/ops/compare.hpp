#pragma once
// data/ops/compare.hpp —— 比较运算，返回 bool 数组。
//
// 规范来源：data_layer_conventions v5.0
//   §25.5  比较结果不参与后续数值通分，用独立的 bool 数组承载
//   §35.3  形状不一致时按广播规则处理
// NaN 语义：任何比较含 NaN 均为 false（IEEE 顺序比较），equal(NaN,NaN) 也是 false；
// 需要"NaN 视为相等"请用 nan_equal()。

#include <cstddef>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/ops/binary.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

template <class A, class B, std::size_t Rank, class F>
[[nodiscard]] Result<DataArray<bool, Rank>> compare_apply(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b,
                                                        F&& f) {
    const auto shp = broadcast_shape(a.shape(), b.shape());
    if (!shp) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(shp.value());
    if (out.size() == 0) {
        return out;
    }
    const Stride<Rank> sa = broadcast_stride(a.shape(), a.stride(), shp.value());
    const Stride<Rank> sb = broadcast_stride(b.shape(), b.stride(), shp.value());
    bool* dst = out.mutable_data();
    const A* pa = a.data();
    const B* pb = b.data();
    for_each_cursor2(shp.value(), sa, sb, [&](std::size_t flat, std::ptrdiff_t oa, std::ptrdiff_t ob) {
        dst[flat] = f(pa[oa], pb[ob]);
    });
    return out;
}

template <class A, class S, std::size_t Rank, class F>
[[nodiscard]] DataArray<bool, Rank> compare_scalar(const DataArray<A, Rank>& a, S scalar, F&& f) {
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    bool* dst = out.mutable_data();
    const A* src = a.data();
    const auto sv = norm_scalar_value(scalar);
    for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = f(src[off], sv);
    });
    return out;
}

}  // namespace detail

#define TERMCHART_DATA_COMPARE(NAME, OP)                                                                 \
    template <class A, class B, std::size_t Rank>                                                        \
    [[nodiscard]] Result<DataArray<bool, Rank>> NAME(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b) { \
        return detail::compare_apply(a, b, [](auto x, auto y) { return x OP y; });                       \
    }                                                                                                    \
    template <class A, class S, std::size_t Rank>                                                        \
    [[nodiscard]] DataArray<bool, Rank> NAME(const DataArray<A, Rank>& a, S scalar) {                    \
        return detail::compare_scalar(a, scalar, [](auto x, auto y) { return x OP y; });                 \
    }                                                                                                    \
    template <class A, class S, std::size_t Rank>                                                        \
    [[nodiscard]] DataArray<bool, Rank> NAME(S scalar, const DataArray<A, Rank>& a) {                    \
        return detail::compare_scalar(a, scalar, [](auto x, auto y) { return y OP x; });                 \
    }

TERMCHART_DATA_COMPARE(equal, ==)
TERMCHART_DATA_COMPARE(not_equal, !=)
TERMCHART_DATA_COMPARE(less, <)
TERMCHART_DATA_COMPARE(less_equal, <=)
TERMCHART_DATA_COMPARE(greater, >)
TERMCHART_DATA_COMPARE(greater_equal, >=)

#undef TERMCHART_DATA_COMPARE

/// NaN 视为相等（数据清洗用）。
template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<bool, Rank>> nan_equal(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b) {
    return detail::compare_apply(a, b, [](auto x, auto y) {
        if constexpr (std::is_floating_point_v<decltype(x)>) {
            if (is_nan(x) && is_nan(y)) {
                return true;
            }
        }
        return x == y;
    });
}

}  // namespace termchart::data
