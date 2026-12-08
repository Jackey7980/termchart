#pragma once
// data/reshape/expand_squeeze.hpp —— 增维 / 降维（秩在编译期变化）。
//
// 规范来源：data_layer_conventions v5.0
//   §23.4  增降维必须由编译期参数指定（模板参数 Dim），不做运行期变秩
//   §23.8  均为步长操作，返回视图

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 在第 Dim 维插入长度 1 的轴（视图）。
template <std::size_t Dim, class T, std::size_t Rank>
    requires(Dim <= Rank)
[[nodiscard]] DataArray<T, Rank + 1> insert_axis(const DataArray<T, Rank>& a) noexcept {
    Shape<Rank + 1> shape{};
    Stride<Rank + 1> stride{};
    std::size_t w = 0;
    for (std::size_t d = 0; d < Rank + 1; ++d) {
        if (d == Dim) {
            shape[d] = 1;
            // 新轴步长取相邻轴的步长，保证偏移不越界（长度为 1 时步长本身不参与寻址）
            stride[d] = (Rank == 0) ? 1 : ((d < Rank) ? a.stride()[d] : a.stride()[Rank - 1]);
        } else {
            shape[d] = a.shape()[w];
            stride[d] = a.stride()[w];
            ++w;
        }
    }
    return DataArray<T, Rank + 1>::share(a.buffer(), shape, stride, a.offset());
}

/// numpy 名：expand_dims。
template <std::size_t Dim, class T, std::size_t Rank>
    requires(Dim <= Rank)
[[nodiscard]] DataArray<T, Rank + 1> expand_dims(const DataArray<T, Rank>& a) noexcept {
    return insert_axis<Dim>(a);
}

/// 压掉第 Dim 维（要求该维长度为 1，否则 InvalidArgument；视图）。
template <std::size_t Dim, class T, std::size_t Rank>
    requires(Dim < Rank && Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> squeeze(const DataArray<T, Rank>& a) noexcept {
    if (a.shape()[Dim] != 1) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    Shape<Rank - 1> shape{};
    Stride<Rank - 1> stride{};
    std::size_t w = 0;
    for (std::size_t d = 0; d < Rank; ++d) {
        if (d == Dim) {
            continue;
        }
        shape[w] = a.shape()[d];
        stride[w] = a.stride()[d];
        ++w;
    }
    return DataArray<T, Rank - 1>::share(a.buffer(), shape, stride, a.offset());
}

}  // namespace termchart::data
