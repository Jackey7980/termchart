#pragma once
// data/ops/nan_ops.hpp —— 忽略纳米级无效值 / 缺失值的归约。
//
// 规范来源：data_layer_conventions v5.0
//   §31.2  缺失值是"系列层标记 + 位图"（Bitset），**不写进 DataArray 的元素**
//   §31.3  浮点 NaN 与位图缺失等价处理：两者都从归约中剔除
//   §26.2  全缺失时 nanmean/nanmin/nanmax 返回 InvalidArgument，nansum 返回 0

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

/// 浮点且非 NaN 才算有效；整型永远有效。
template <class T>
[[nodiscard]] constexpr bool skip_payload(const T& v) noexcept {
    if constexpr (std::is_floating_point_v<T>) {
        return std::isnan(v);
    } else {
        return false;
    }
}

}  // namespace detail

/// 跳过 NaN 的求和。
template <class T, std::size_t Rank>
[[nodiscard]] T nansum(const DataArray<T, Rank>& a) {
    T acc{};
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!detail::skip_payload(src[off])) {
            acc = acc + src[off];
        }
    });
    return acc;
}

/// 跳过位图标记为无效的位置（系列层缺失值）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<T> nansum(const DataArray<T, Rank>& a, const Bitset& invalid) {
    if (invalid.size() < a.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    T acc{};
    const T* src = a.data();
    std::size_t flat = 0;
    bool bad = false;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        const bool ok = invalid.test(flat) && !detail::skip_payload(src[off]);
        if (ok) {
            acc = acc + src[off];
        }
        ++flat;
    });
    if (bad) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return acc;
}

/// 跳过 NaN 的均值（全部无效 → InvalidArgument）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> nanmean(const DataArray<T, Rank>& a) {
    f64 acc = 0.0;
    std::size_t n = 0;
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!detail::skip_payload(src[off])) {
            acc += static_cast<f64>(src[off]);
            ++n;
        }
    });
    if (n == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return acc / static_cast<f64>(n);
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> nanmean(const DataArray<T, Rank>& a, const Bitset& invalid) {
    if (invalid.size() < a.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    f64 acc = 0.0;
    std::size_t n = 0;
    std::size_t flat = 0;
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (invalid.test(flat) && !detail::skip_payload(src[off])) {
            acc += static_cast<f64>(src[off]);
            ++n;
        }
        ++flat;
    });
    if (n == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return acc / static_cast<f64>(n);
}

/// 跳过 NaN 的最小值。
template <class T, std::size_t Rank>
[[nodiscard]] Result<T> nanmin(const DataArray<T, Rank>& a) {
    const T* src = a.data();
    bool has = false;
    T best{};
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (detail::skip_payload(src[off])) {
            return;
        }
        if (!has || src[off] < best) {
            best = src[off];
            has = true;
        }
    });
    if (!has) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return best;
}

/// 跳过 NaN 的最大值。
template <class T, std::size_t Rank>
[[nodiscard]] Result<T> nanmax(const DataArray<T, Rank>& a) {
    const T* src = a.data();
    bool has = false;
    T best{};
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (detail::skip_payload(src[off])) {
            return;
        }
        if (!has || best < src[off]) {
            best = src[off];
            has = true;
        }
    });
    if (!has) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return best;
}

/// 跳过 NaN 的方差（ddof 默认 0）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> nanvar(const DataArray<T, Rank>& a, std::size_t ddof = 0) {
    f64 s = 0.0;
    std::size_t n = 0;
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!detail::skip_payload(src[off])) {
            s += static_cast<f64>(src[off]);
            ++n;
        }
    });
    if (n == 0 || n <= ddof) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const f64 mu = s / static_cast<f64>(n);
    f64 m2 = 0.0;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!detail::skip_payload(src[off])) {
            const f64 d = static_cast<f64>(src[off]) - mu;
            m2 += d * d;
        }
    });
    return m2 / static_cast<f64>(n - ddof);
}

}  // namespace termchart::data
