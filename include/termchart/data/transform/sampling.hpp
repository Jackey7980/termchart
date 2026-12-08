#pragma once
// data/transform/sampling.hpp —— 降采样与插值。
//
// 规范来源：data_layer_conventions v5.0
//   §34.7  降采样 = 分块聚合（均值），块内不足因子时按实际个数平均
//   §34.8  抽点（decimate）取每块首点，保留极值形态交给 lttb 类算法
//   §34.9  线性插值要求 x 单调递增；越界查询钳到端点（不外插）

#include <cmath>
#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"

namespace termchart::data {

/// 分块均值降采样：输出长度 = ceil(n / factor)。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, 1>> downsample_mean(const DataArray<T, Rank>& a, std::size_t factor) {
    if (factor == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    const std::size_t m = (n + factor - 1) / factor;
    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{m});
    if (m == 0) {
        return out;
    }
    f64* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < m; ++i) {
        const std::size_t b = i * factor;
        const std::size_t e = (b + factor < n) ? (b + factor) : n;
        f64 s = 0.0;
        for (std::size_t k = b; k < e; ++k) {
            s += static_cast<f64>(src[k]);
        }
        dst[i] = s / static_cast<f64>(e - b);
    }
    return out;
}

/// 分块首点抽样：输出长度 = ceil(n / factor)。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, 1>> decimate(const DataArray<T, Rank>& a, std::size_t factor) {
    if (factor == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    const std::size_t m = (n + factor - 1) / factor;
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{m});
    if (m == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = flat.data();
    for (std::size_t i = 0; i < m; ++i) {
        dst[i] = src[i * factor];
    }
    return out;
}

/// 线性插值：给定样本 (x[i], y[i])，求 xq 处的值；x 必须严格递增。
template <class X, class Y, class Q>
[[nodiscard]] Result<DataArray<f64, 1>> interpolate_linear(const DataArray<X, 1>& x, const DataArray<Y, 1>& y,
                                                           const DataArray<Q, 1>& xq) {
    const std::size_t n = x.shape()[0];
    if (n != y.shape()[0] || n == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const X* px = x.data();
    const Y* py = y.data();
    const Q* pq = xq.data();
    const std::ptrdiff_t sx = x.stride()[0];
    const std::ptrdiff_t sy = y.stride()[0];
    const std::ptrdiff_t sq = xq.stride()[0];

    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{xq.shape()[0]});
    if (out.size() == 0) {
        return out;
    }
    f64* dst = out.mutable_data();

    for (std::size_t i = 0; i < xq.shape()[0]; ++i) {
        const f64 q = static_cast<f64>(pq[static_cast<std::ptrdiff_t>(i) * sq]);
        // 端点钳制
        if (q <= static_cast<f64>(px[0])) {
            dst[i] = static_cast<f64>(py[0]);
            continue;
        }
        if (q >= static_cast<f64>(px[static_cast<std::ptrdiff_t>(n - 1) * sx])) {
            dst[i] = static_cast<f64>(py[static_cast<std::ptrdiff_t>(n - 1) * sy]);
            continue;
        }
        // 二分定位区间
        std::size_t lo = 0;
        std::size_t hi = n - 1;
        while (hi - lo > 1) {
            const std::size_t mid = lo + (hi - lo) / 2;
            if (static_cast<f64>(px[static_cast<std::ptrdiff_t>(mid) * sx]) <= q) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        const f64 x0 = static_cast<f64>(px[static_cast<std::ptrdiff_t>(lo) * sx]);
        const f64 x1 = static_cast<f64>(px[static_cast<std::ptrdiff_t>(hi) * sx]);
        const f64 y0 = static_cast<f64>(py[static_cast<std::ptrdiff_t>(lo) * sy]);
        const f64 y1 = static_cast<f64>(py[static_cast<std::ptrdiff_t>(hi) * sy]);
        const f64 span = x1 - x0;
        dst[i] = (span > 0.0) ? (y0 + (y1 - y0) * ((q - x0) / span)) : y0;
    }
    return out;
}

}  // namespace termchart::data
