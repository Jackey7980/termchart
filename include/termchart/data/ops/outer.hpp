#pragma once
// data/ops/outer.hpp —— 外积 / 外运算。
//
// 规范来源：data_layer_conventions v5.0 §27.4（外积形状 {m, n}，行主序），
// §24.8（若元素是 Unit，逐分量相乘）。

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 外积：out[i, j] = a[i] * b[j]。
template <class A, class B>
[[nodiscard]] DataArray<common_element_t<A, B>, 2> outer(const DataArray<A, 1>& a, const DataArray<B, 1>& b) {
    using R = common_element_t<A, B>;
    const std::size_t m = a.shape()[0];
    const std::size_t n = b.shape()[0];
    DataArray<R, 2> out = DataArray<R, 2>::create(Shape<2>{m, n});
    if (m == 0 || n == 0) {
        return out;
    }
    R* dst = out.mutable_data();
    const A* pa = a.data();
    const B* pb = b.data();
    const std::ptrdiff_t sa = a.stride()[0];
    const std::ptrdiff_t sb = b.stride()[0];
    for (std::size_t i = 0; i < m; ++i) {
        const A av = pa[static_cast<std::ptrdiff_t>(i) * sa];
        const std::size_t row = i * n;
        for (std::size_t j = 0; j < n; ++j) {
            dst[row + j] = detail::element_map2<R>(av, pb[static_cast<std::ptrdiff_t>(j) * sb],
                                                  [](auto x, auto y) { return x * y; });
        }
    }
    return out;
}

/// 外和：out[i, j] = a[i] + b[j]（热力图式的坐标叠加常用）。
template <class A, class B>
[[nodiscard]] DataArray<common_element_t<A, B>, 2> outer_sum(const DataArray<A, 1>& a, const DataArray<B, 1>& b) {
    using R = common_element_t<A, B>;
    const std::size_t m = a.shape()[0];
    const std::size_t n = b.shape()[0];
    DataArray<R, 2> out = DataArray<R, 2>::create(Shape<2>{m, n});
    if (m == 0 || n == 0) {
        return out;
    }
    R* dst = out.mutable_data();
    const A* pa = a.data();
    const B* pb = b.data();
    const std::ptrdiff_t sa = a.stride()[0];
    const std::ptrdiff_t sb = b.stride()[0];
    for (std::size_t i = 0; i < m; ++i) {
        const A av = pa[static_cast<std::ptrdiff_t>(i) * sa];
        const std::size_t row = i * n;
        for (std::size_t j = 0; j < n; ++j) {
            dst[row + j] = detail::element_map2<R>(av, pb[static_cast<std::ptrdiff_t>(j) * sb],
                                                  [](auto x, auto y) { return x + y; });
        }
    }
    return out;
}

}  // namespace termchart::data
