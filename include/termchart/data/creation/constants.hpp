#pragma once
// data/creation/constants.hpp —— 填充常数的创建函数。
//
// 规范来源：data_layer_conventions v5.0 §14（新数组一律 own，独占所有权）、
// §22.2（共享缓冲区）、§24.3（无异常，失败用 Result）。

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 全 0（§14 own：独立缓冲）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> zeros(Shape<Rank> shape) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() != 0) {
        T* p = out.mutable_data();
        for (std::size_t i = 0; i < out.size(); ++i) {
            p[i] = T{};
        }
    }
    return out;
}

/// 全 1。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> ones(Shape<Rank> shape) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() != 0) {
        T* p = out.mutable_data();
        for (std::size_t i = 0; i < out.size(); ++i) {
            p[i] = to<T>(1);
        }
    }
    return out;
}

/// 未初始化（明确要求性能、且随后立即全量写入时用）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> empty(Shape<Rank> shape) {
    return DataArray<T, Rank>::create(shape);
}

/// 全部填同一个值。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> full(Shape<Rank> shape, T value) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() != 0) {
        T* p = out.mutable_data();
        for (std::size_t i = 0; i < out.size(); ++i) {
            p[i] = value;
        }
    }
    return out;
}

/// 二维单位阵的矩形推广：rows×cols，主对角放 diag_value。
template <class T = f64>
[[nodiscard]] DataArray<T, 2> eye(std::size_t rows, std::size_t cols, T diag_value = to<T>(1)) {
    DataArray<T, 2> out = zeros<T, 2>(Shape<2>{rows, cols});
    if (out.size() != 0) {
        T* p = out.mutable_data();
        const std::size_t n = rows < cols ? rows : cols;
        for (std::size_t i = 0; i < n; ++i) {
            p[i * cols + i] = diag_value;
        }
    }
    return out;
}

/// 方阵单位阵。
template <class T = f64>
[[nodiscard]] DataArray<T, 2> identity(std::size_t n, T diag_value = to<T>(1)) {
    return eye<T>(n, n, diag_value);
}

// ---------------------------------------------------------------------------
// *_like：按既有数组的形状创建，不读它的元素
// ---------------------------------------------------------------------------
template <class T, class U, std::size_t Rank>
[[nodiscard]] DataArray<U, Rank> zeros_like(const DataArray<T, Rank>& like) {
    return zeros<U, Rank>(like.shape());
}

template <class T, class U, std::size_t Rank>
[[nodiscard]] DataArray<U, Rank> ones_like(const DataArray<T, Rank>& like) {
    return ones<U, Rank>(like.shape());
}

template <class T, class U, std::size_t Rank>
[[nodiscard]] DataArray<U, Rank> full_like(const DataArray<T, Rank>& like, U value) {
    return full<U, Rank>(like.shape(), value);
}

template <class T, class U, std::size_t Rank>
[[nodiscard]] DataArray<U, Rank> empty_like(const DataArray<T, Rank>& like) {
    return empty<U, Rank>(like.shape());
}

}  // namespace termchart::data
