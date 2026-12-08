#pragma once
// data/reshape/transpose.hpp —— 维度重排（转置）。
//
// 规范来源：data_layer_conventions v5.0
//   §23.8  转置是纯步长重排，必须返回视图（零拷贝）
//   §23.9  置换必须构成 0..Rank-1 的排列，否则 InvalidArgument

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 二维转置（视图）。
template <class T>
[[nodiscard]] DataArray<T, 2> transpose(const DataArray<T, 2>& a) noexcept {
    return DataArray<T, 2>::share(a.buffer(), Shape<2>{a.shape()[1], a.shape()[0]},
                                  Stride<2>{a.stride()[1], a.stride()[0]}, a.offset());
}

/// 交换任意两维（视图）。
template <std::size_t A, std::size_t B, class T, std::size_t Rank>
    requires(A < Rank && B < Rank)
[[nodiscard]] DataArray<T, Rank> swap_axes(const DataArray<T, Rank>& a) noexcept {
    Shape<Rank> shape = a.shape();
    Stride<Rank> stride = a.stride();
    const std::size_t ts = shape[A];
    shape[A] = shape[B];
    shape[B] = ts;
    const std::ptrdiff_t td = stride[A];
    stride[A] = stride[B];
    stride[B] = td;
    return DataArray<T, Rank>::share(a.buffer(), shape, stride, a.offset());
}

/// 一般置换：perm[new_axis] = 旧轴号。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> transpose(const DataArray<T, Rank>& a, const std::size_t (&perm)[Rank]) {
    // 校验是排列
    std::size_t seen[kMaxRank]{};
    for (std::size_t i = 0; i < Rank; ++i) {
        if (perm[i] >= Rank || seen[perm[i]] != 0) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
        seen[perm[i]] = 1;
    }
    Shape<Rank> shape{};
    Stride<Rank> stride{};
    for (std::size_t i = 0; i < Rank; ++i) {
        shape[i] = a.shape()[perm[i]];
        stride[i] = a.stride()[perm[i]];
    }
    return DataArray<T, Rank>::share(a.buffer(), shape, stride, a.offset());
}

/// 三维转置的常用别名（图像/体素场景）。
template <class T>
[[nodiscard]] Result<DataArray<T, 3>> transpose(const DataArray<T, 3>& a, std::size_t p0, std::size_t p1,
                                                std::size_t p2) {
    const std::size_t perm[3] = {p0, p1, p2};
    return transpose<T, 3>(a, perm);
}

}  // namespace termchart::data
