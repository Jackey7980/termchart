#pragma once
// data/reshape/ravel_flatten.hpp —— 展平。
//
// 规范来源：data_layer_conventions v5.0
//   §23.7  ravel 能共享就共享（连续时视图），否则拷贝；flatten 永远拷贝
//   §23.3  负步长视图（flip 结果）按逻辑顺序展平，因此也必须拷贝

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 展平：连续且正向视图 → 零拷贝视图；否则按行主序物化（转置/负步长/切片都必须拷贝）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, 1>> ravel(const DataArray<T, Rank>& a) {
    if (a.contiguous() && a.offset() == 0) {
        auto view = a.template reshape<1>(Shape<1>{a.size()});
        if (view) {
            return view.value();
        }
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{a.size()});
    if (out.size() != 0) {
        T* dst = out.mutable_data();
        const T* src = a.data();
        detail::for_each_cursor1(a.shape(), a.stride(),
                                 [&](std::size_t flat, std::ptrdiff_t off) { dst[flat] = src[off]; });
    }
    return out;
}

/// 展平（总是副本，与 ravel 的区别是语义上保证独立）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> flatten(const DataArray<T, Rank>& a) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{a.size()});
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(),
                             [&](std::size_t flat, std::ptrdiff_t off) { dst[flat] = src[off]; });
    return out;
}

}  // namespace termchart::data
