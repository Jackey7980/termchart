#pragma once
// data/transform/fillna.hpp —— 缺失值填补。
//
// 规范来源：data_layer_conventions v5.0
//   §31.5  填补只作用于标记位置，不改变数组形状
//   §31.6  forward/backward 填补在首个有效值之前（或之后）保持原缺失
//   §31.7  NaN 与位图缺失统一处理

#include <cmath>
#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/core/mask.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

template <class T>
[[nodiscard]] constexpr bool is_missing_payload(const T& v) noexcept {
    if constexpr (std::is_floating_point_v<T>) {
        return std::isnan(static_cast<f64>(v));
    } else {
        return false;
    }
}

}  // namespace detail

/// 用常量替换 NaN（只对浮点有意义）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> fillna(const DataArray<T, Rank>& a, T value) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = detail::is_missing_payload(src[off]) ? value : src[off];
    });
    return out;
}

/// 用位图标记缺失位置并填定值（任意元素类型）。
///
/// 命名说明：`fill_missing` 这个名字归 data/series/fill_missing.hpp 的「按策略填充」
/// （ForwardFill / LinearInterp / Drop）；本函数按位图 + 定值，语义不同，故叫 fill_invalid。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> fill_invalid(const DataArray<T, Rank>& a, const Bitset& invalid, T value) {
    if (invalid.size() < a.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    std::size_t flat = 0;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        dst[flat] = (invalid.test(flat) && !detail::is_missing_payload(src[off])) ? src[off] : value;
        ++flat;
    });
    return out;
}

/// 前向填补（用上一个有效值）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> fill_forward(const DataArray<T, Rank>& a) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    bool has_last = false;
    T last{};
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        if (detail::is_missing_payload(src[off])) {
            dst[flat] = has_last ? last : src[off];
        } else {
            last = src[off];
            has_last = true;
            dst[flat] = src[off];
        }
    });
    return out;
}

/// 后向填补（用下一个有效值）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> fill_backward(const DataArray<T, Rank>& a) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    // 逆序遍历：用显式扁平收集 + 反向写
    const std::size_t n = a.size();
    T* dst = out.mutable_data();
    const T* src = a.data();
    // 先把逻辑序抽出来（步长可能非连续）
    std::size_t flat = 0;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t f, std::ptrdiff_t off) { dst[f] = src[off]; });
    (void)flat;
    bool has_next = false;
    T next{};
    for (std::size_t i = n; i-- > 0;) {
        if (detail::is_missing_payload(dst[i])) {
            if (has_next) {
                dst[i] = next;
            }
        } else {
            next = dst[i];
            has_next = true;
        }
    }
    return out;
}

}  // namespace termchart::data
