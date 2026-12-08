#pragma once
// data/transform/rolling.hpp —— 滑动窗口统计。
//
// 规范来源：data_layer_conventions v5.0
//   §34.4  窗口不足的位置返回剩余部分的有效值（partial window），不补 NaN
//   §34.5  centered=false 时右对齐（尾部对齐当前位置），centered=true 时居中
//   §34.6  窗口长度 1 等价恒等，0 或大于长度 → InvalidArgument

#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"

namespace termchart::data {

namespace detail {

/// 计算每个输出位置对应的输入窗口 [begin, end)。
inline bool window_range(std::size_t i, std::size_t n, std::size_t window, bool centered, std::size_t& begin,
                         std::size_t& end) noexcept {
    if (centered) {
        const std::size_t half = window / 2;
        begin = (i > half) ? (i - half) : 0;
        end = i + (window - half);
        if (end > n) {
            end = n;
        }
    } else {
        end = i + 1;
        begin = (end >= window) ? (end - window) : 0;
    }
    return begin < end;
}

}  // namespace detail

/// 滑动均值。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, 1>> rolling_mean(const DataArray<T, Rank>& a, std::size_t window,
                                                    bool centered = false) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (window == 0 || window > n) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{n});
    f64* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t b = 0;
        std::size_t e = 0;
        detail::window_range(i, n, window, centered, b, e);
        f64 s = 0.0;
        for (std::size_t k = b; k < e; ++k) {
            s += static_cast<f64>(src[k]);
        }
        dst[i] = s / static_cast<f64>(e - b);
    }
    return out;
}

/// 滑动求和。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, 1>> rolling_sum(const DataArray<T, Rank>& a, std::size_t window,
                                                   bool centered = false) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (window == 0 || window > n) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{n});
    f64* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t b = 0;
        std::size_t e = 0;
        detail::window_range(i, n, window, centered, b, e);
        f64 s = 0.0;
        for (std::size_t k = b; k < e; ++k) {
            s += static_cast<f64>(src[k]);
        }
        dst[i] = s;
    }
    return out;
}

/// 滑动标准差。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, 1>> rolling_std(const DataArray<T, Rank>& a, std::size_t window,
                                                   bool centered = false, std::size_t ddof = 0) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (window == 0 || window > n) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{n});
    f64* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t b = 0;
        std::size_t e = 0;
        detail::window_range(i, n, window, centered, b, e);
        const std::size_t cnt = e - b;
        f64 s = 0.0;
        for (std::size_t k = b; k < e; ++k) {
            s += static_cast<f64>(src[k]);
        }
        const f64 mu = s / static_cast<f64>(cnt);
        f64 m2 = 0.0;
        for (std::size_t k = b; k < e; ++k) {
            const f64 d = static_cast<f64>(src[k]) - mu;
            m2 += d * d;
        }
        dst[i] = (cnt > ddof) ? std::sqrt(m2 / static_cast<f64>(cnt - ddof)) : 0.0;
    }
    return out;
}

/// 滑动极值（窗口内最大 / 最小）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, 1>> rolling_max(const DataArray<T, Rank>& a, std::size_t window,
                                                 bool centered = false) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (window == 0 || window > n) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    T* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t b = 0;
        std::size_t e = 0;
        detail::window_range(i, n, window, centered, b, e);
        T best = src[b];
        for (std::size_t k = b + 1; k < e; ++k) {
            if (best < src[k]) {
                best = src[k];
            }
        }
        dst[i] = best;
    }
    return out;
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, 1>> rolling_min(const DataArray<T, Rank>& a, std::size_t window,
                                                 bool centered = false) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (window == 0 || window > n) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    T* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t b = 0;
        std::size_t e = 0;
        detail::window_range(i, n, window, centered, b, e);
        T best = src[b];
        for (std::size_t k = b + 1; k < e; ++k) {
            if (src[k] < best) {
                best = src[k];
            }
        }
        dst[i] = best;
    }
    return out;
}

}  // namespace termchart::data
