#pragma once
// data/reshape/reshape.hpp —— 重塑形状（可改秩）。
//
// 规范来源：data_layer_conventions v5.0
//   §23.6  元素数必须守恒，否则 InvalidArgument
//   §23.7  连续数组重塑返回视图；非连续物化后再共享
// 说明：DataArray 自带成员 reshape<NewRank>(Shape)，此处只提供自由函数外观，
//       让算法代码不必写 a.reshape<>(...) 的模板尖括号。

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 重塑（元素数守恒）。NewRank 可不同于 Rank。
template <class T, std::size_t Rank, std::size_t NewRank>
[[nodiscard]] Result<DataArray<T, NewRank>> reshape_to(const DataArray<T, Rank>& a, Shape<NewRank> shape) noexcept {
    return a.template reshape<NewRank>(shape);
}

/// 一维 → 二维（rows×cols），元素数不一致直接失败。
template <class T>
[[nodiscard]] Result<DataArray<T, 2>> reshape_to(const DataArray<T, 1>& a, std::size_t rows, std::size_t cols) noexcept {
    if (rows * cols != a.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return a.template reshape<2>(Shape<2>{rows, cols});
}

/// 二维 → 一维（行主序）。
template <class T>
[[nodiscard]] DataArray<T, 1> flatten_to_1d(const DataArray<T, 2>& a) noexcept {
    const auto r = a.template reshape<1>(Shape<1>{a.size()});
    if (!r) {
        return DataArray<T, 1>{};
    }
    return r.value();
}

}  // namespace termchart::data
