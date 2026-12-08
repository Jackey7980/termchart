#pragma once
// data/indexing/take_put.hpp —— 按索引批量取值 / 写值。
//
// 规范来源：data_layer_conventions v5.0
//   §23.5  花式索引必然产生新形状 → 返回 own 数组（不做视图）
//   §24.3  越界下标返回 Result，不静默跳过
//   §30    一次算完尾部循环，避免每元素重算下标

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 沿第 0 维按 idx 重排行：out[i, ...] = a[idx[i], ...]。
/// idx 越界（含负索引归一后仍越界）直接报 OutOfRange。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> take(const DataArray<T, Rank>& a, const DataArray<i64, 1>& idx) {
    const std::size_t n0 = a.shape()[0];
    const std::size_t m = idx.shape()[0];
    Shape<Rank> shape = a.shape();
    shape[0] = m;

    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() == 0) {
        return out;
    }

    const std::size_t cell = (n0 == 0) ? 0 : a.size() / n0;
    const i64* pi = idx.data();
    const std::ptrdiff_t istep = idx.stride()[0];
    const T* src = a.data();
    T* dst = out.mutable_data();

    // 尾部各维步长（第 0 维之外）
    std::size_t tail_idx[kMaxRank]{};
    for (std::size_t k = 0; k < m; ++k) {
        std::ptrdiff_t r = static_cast<std::ptrdiff_t>(pi[static_cast<std::ptrdiff_t>(k) * istep]);
        if (r < 0) {
            r += static_cast<std::ptrdiff_t>(n0);
        }
        if (r < 0 || static_cast<std::size_t>(r) >= n0) {
            return Unexpected{ErrorCode::OutOfRange};
        }
        const std::ptrdiff_t row_off = a.stride()[0] * r;
        std::ptrdiff_t off = row_off;
        for (std::size_t d = 1; d < Rank; ++d) {
            tail_idx[d] = 0;
        }
        const std::size_t base = k * cell;
        for (std::size_t t = 0; t < cell; ++t) {
            dst[base + t] = src[off];
            if constexpr (Rank > 1) {
                for (std::size_t d = Rank; d-- > 1;) {
                    ++tail_idx[d];
                    off += a.stride()[d];
                    if (tail_idx[d] < a.shape()[d]) {
                        break;
                    }
                    off -= static_cast<std::ptrdiff_t>(tail_idx[d]) * a.stride()[d];
                    tail_idx[d] = 0;
                }
            }
        }
    }
    return out;
}

/// 一维取值：out[i] = a[idx[i]]。
template <class T>
[[nodiscard]] Result<DataArray<T, 1>> take(const DataArray<T, 1>& a, const DataArray<i64, 1>& idx) {
    return take<T, 1>(a, idx);
}

/// 写回：a[idx[i]] = values[i]。要求两者元素个数一致；写前自动处理 COW。
/// idx 重复时后写覆盖前写（与 NumPy 一致，不做累加）。
template <class T>
[[nodiscard]] Status put(DataArray<T, 1>& a, const DataArray<i64, 1>& idx, const DataArray<T, 1>& values) {
    if (idx.shape()[0] != values.shape()[0]) {
        return ErrorCode::InvalidArgument;
    }
    const std::size_t n = a.shape()[0];
    T* dst = a.mutable_data();
    const i64* pi = idx.data();
    const T* pv = values.data();
    const std::ptrdiff_t istep = idx.stride()[0];
    const std::ptrdiff_t vstep = values.stride()[0];
    const std::ptrdiff_t astep = a.stride()[0];

    // 先做全量越界检查，避免"写了一半才失败"
    for (std::size_t k = 0; k < idx.shape()[0]; ++k) {
        std::ptrdiff_t r = static_cast<std::ptrdiff_t>(pi[static_cast<std::ptrdiff_t>(k) * istep]);
        if (r < 0) {
            r += static_cast<std::ptrdiff_t>(n);
        }
        if (r < 0 || static_cast<std::size_t>(r) >= n) {
            return ErrorCode::OutOfRange;
        }
    }
    for (std::size_t k = 0; k < idx.shape()[0]; ++k) {
        std::ptrdiff_t r = static_cast<std::ptrdiff_t>(pi[static_cast<std::ptrdiff_t>(k) * istep]);
        if (r < 0) {
            r += static_cast<std::ptrdiff_t>(n);
        }
        dst[r * astep] = pv[static_cast<std::ptrdiff_t>(k) * vstep];
    }
    return ErrorCode::Ok;
}

/// 布尔掩码压缩：把 mask 为真的元素按原顺序抽成一维（对标 a[mask]）。
template <class T>
[[nodiscard]] Result<DataArray<T, 1>> compress(const DataArray<T, 1>& a, const DataArray<bool, 1>& mask) {
    if (a.shape()[0] != mask.shape()[0]) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    std::size_t n = 0;
    const bool* pm = mask.data();
    const std::ptrdiff_t mstep = mask.stride()[0];
    for (std::size_t i = 0; i < mask.shape()[0]; ++i) {
        if (pm[static_cast<std::ptrdiff_t>(i) * mstep]) {
            ++n;
        }
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    if (n == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    const std::ptrdiff_t astep = a.stride()[0];
    std::size_t w = 0;
    for (std::size_t i = 0; i < mask.shape()[0]; ++i) {
        if (pm[static_cast<std::ptrdiff_t>(i) * mstep]) {
            dst[w++] = src[static_cast<std::ptrdiff_t>(i) * astep];
        }
    }
    return out;
}

}  // namespace termchart::data
