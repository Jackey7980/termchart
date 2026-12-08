#pragma once
// data/transform/normalize.hpp —— 归一化 / 标准化。
//
// 规范来源：data_layer_conventions v5.0
//   §34.1  缩放类算子统一输出 f64（避免整型截断把坐标压平）
//   §34.2  退化情形（max==min、std==0、空数组）不产生 NaN，返回常量输出并记录语义
//   §34.3  分位数走排序，不做直方图近似

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/ops/reduce.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"
#include "termchart/data/sort_search/sort.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 线性映射到 [lo, hi]（默认 [0,1]）。常量输入映射为 lo。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, Rank>> min_max_scale(const DataArray<T, Rank>& a, f64 lo = 0.0, f64 hi = 1.0) {
    if (a.size() == 0) {
        return DataArray<f64, Rank>::create(a.shape());
    }
    const auto mn = min(a);
    const auto mx = max(a);
    if (!mn || !mx) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const f64 vmin = static_cast<f64>(mn.value());
    const f64 vmax = static_cast<f64>(mx.value());
    const f64 span = vmax - vmin;

    DataArray<f64, Rank> out = DataArray<f64, Rank>::create(a.shape());
    f64* dst = out.mutable_data();
    const T* src = a.data();
    if (span <= 0.0) {
        detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t) { dst[flat] = lo; });
        return out;
    }
    const f64 scale = (hi - lo) / span;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = lo + (static_cast<f64>(src[off]) - vmin) * scale;
    });
    return out;
}

/// z-score 标准化：(x - mean) / std；std==0 时输出 0。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, Rank>> zscore(const DataArray<T, Rank>& a, std::size_t ddof = 0) {
    if (a.size() == 0) {
        return DataArray<f64, Rank>::create(a.shape());
    }
    const auto m = mean(a);
    const auto s = std_dev(a, ddof);
    if (!m || !s) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const f64 mu = m.value();
    const f64 sd = s.value();
    DataArray<f64, Rank> out = DataArray<f64, Rank>::create(a.shape());
    f64* dst = out.mutable_data();
    const T* src = a.data();
    if (sd <= 0.0) {
        detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t) { dst[flat] = 0.0; });
        return out;
    }
    const f64 inv = 1.0 / sd;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = (static_cast<f64>(src[off]) - mu) * inv;
    });
    return out;
}

/// 分位数（线性插值，与 NumPy 默认 'linear' 一致）；q ∈ [0,1]。
template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> quantile(const DataArray<T, Rank>& a, f64 q) {
    if (a.size() == 0 || q < 0.0 || q > 1.0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const DataArray<T, 1> sorted = sort_flat(a);
    const f64 pos = q * static_cast<f64>(sorted.size() - 1);
    const std::size_t i = static_cast<std::size_t>(pos);
    const f64 frac = pos - static_cast<f64>(i);
    const T* p = sorted.data();
    if (i + 1 >= sorted.size()) {
        return static_cast<f64>(p[sorted.size() - 1]);
    }
    const f64 lo = static_cast<f64>(p[i]);
    const f64 hi = static_cast<f64>(p[i + 1]);
    return lo + (hi - lo) * frac;
}

/// 中位数。
template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> median(const DataArray<T, Rank>& a) {
    return quantile(a, 0.5);
}

/// 稳健标准化：中位数中心 + IQR 尺度（异常值不放大）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, Rank>> robust_scale(const DataArray<T, Rank>& a) {
    const auto med = median(a);
    const auto q1 = quantile(a, 0.25);
    const auto q3 = quantile(a, 0.75);
    if (!med || !q1 || !q3) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const f64 iqr = q3.value() - q1.value();
    DataArray<f64, Rank> out = DataArray<f64, Rank>::create(a.shape());
    f64* dst = out.mutable_data();
    const T* src = a.data();
    const f64 c = med.value();
    if (iqr <= 0.0) {
        detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t) { dst[flat] = 0.0; });
        return out;
    }
    const f64 inv = 1.0 / iqr;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = (static_cast<f64>(src[off]) - c) * inv;
    });
    return out;
}

}  // namespace termchart::data
