#pragma once
// data/ops/logic.hpp —— 逻辑运算与 any/all 归约。
//
// 规范来源：data_layer_conventions v5.0
//   §25.5  布尔数组与数值数组分离；数值参与逻辑运算时按"非 0 即真"
//   §31.4  缺失值（mask）不参与逻辑判断，调用方应先 fillna / dropna
//   §24.3  归约失败（空数组）返回值用 Result

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

template <class T>
[[nodiscard]] constexpr bool truthy(const T& v) noexcept {
    if constexpr (is_unit_like_v<T>) {
        for (std::size_t k = 0; k < unit_n_of_v<T>; ++k) {
            if (v[k] != 0) {
                return true;
            }
        }
        return false;
    } else {
        return v != T{0};
    }
}

template <class A, std::size_t Rank, class F>
[[nodiscard]] DataArray<bool, Rank> logic_unary(const DataArray<A, Rank>& a, F&& f) {
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    bool* dst = out.mutable_data();
    const A* src = a.data();
    for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = f(truthy(src[off]));
    });
    return out;
}

template <class A, class B, std::size_t Rank, class F>
[[nodiscard]] Result<DataArray<bool, Rank>> logic_binary(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b,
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
        dst[flat] = f(truthy(pa[oa]), truthy(pb[ob]));
    });
    return out;
}

}  // namespace detail

template <class A, std::size_t Rank>
[[nodiscard]] DataArray<bool, Rank> logical_not(const DataArray<A, Rank>& a) {
    return detail::logic_unary(a, [](bool v) { return !v; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<bool, Rank>> logical_and(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b) {
    return detail::logic_binary(a, b, [](bool x, bool y) { return x && y; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<bool, Rank>> logical_or(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b) {
    return detail::logic_binary(a, b, [](bool x, bool y) { return x || y; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<bool, Rank>> logical_xor(const DataArray<A, Rank>& a, const DataArray<B, Rank>& b) {
    return detail::logic_binary(a, b, [](bool x, bool y) { return x != y; });
}

/// any：空数组为 false。
template <class A, std::size_t Rank>
[[nodiscard]] bool any(const DataArray<A, Rank>& a) {
    const A* src = a.data();
    bool hit = false;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!hit && detail::truthy(src[off])) {
            hit = true;
        }
    });
    return hit;
}

/// all：空数组为 true（与 std::all_of 一致）。
template <class A, std::size_t Rank>
[[nodiscard]] bool all(const DataArray<A, Rank>& a) {
    const A* src = a.data();
    bool ok = true;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (ok && !detail::truthy(src[off])) {
            ok = false;
        }
    });
    return ok;
}

/// 与 any 相反的便捷入口。
template <class A, std::size_t Rank>
[[nodiscard]] bool none(const DataArray<A, Rank>& a) {
    return !any(a);
}

}  // namespace termchart::data
