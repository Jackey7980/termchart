#pragma once
// data/creation/sequences.hpp —— 等差 / 等比 / 对数序列。
//
// 规范来源：data_layer_conventions v5.0 §24.3（失败用 Result，不抛异常）、
// §19（整型算术不做隐式浮点化）。

#include <cmath>
#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// np.arange 语义：[start, stop)，按 step 递增；step 为 0 直接拒绝。
/// 元素个数按 NumPy 的 (stop-start)/step 向上取整、截断到非负。
template <class T = f64>
[[nodiscard]] Result<DataArray<T, 1>> arange(T start, T stop, T step) {
    if constexpr (std::is_floating_point_v<T>) {
        if (!(step > T{0}) && !(step < T{0})) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
    } else {
        if (step == T{0}) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
    }

    const f64 span = (static_cast<f64>(stop) - static_cast<f64>(start)) / static_cast<f64>(step);
    if (!(span > 0.0)) {
        return DataArray<T, 1>::create(Shape<1>{0});
    }
    const std::size_t n = static_cast<std::size_t>(std::ceil(span - 1e-12));
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    T* p = out.mutable_data();
    for (std::size_t i = 0; i < n; ++i) {
        p[i] = static_cast<T>(static_cast<f64>(start) + static_cast<f64>(i) * static_cast<f64>(step));
    }
    return out;
}

/// arange 的默认步长 1 版本。
template <class T = f64>
[[nodiscard]] Result<DataArray<T, 1>> arange(T start, T stop) {
    return arange<T>(start, stop, to<T>(1));
}

/// np.linspace 语义：闭区间 [start, stop] 上等距 n 个点；n<=1 时单点或空。
template <class T = f64>
[[nodiscard]] DataArray<T, 1> linspace(T start, T stop, std::size_t n) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    if (n == 0) {
        return out;
    }
    T* p = out.mutable_data();
    p[0] = start;
    if (n == 1) {
        return out;
    }
    if (n == 2) {
        p[1] = stop;
        return out;
    }
    const f64 first = static_cast<f64>(start);
    const f64 step = (static_cast<f64>(stop) - first) / static_cast<f64>(n - 1);
    for (std::size_t i = 1; i + 1 < n; ++i) {
        p[i] = static_cast<T>(first + step * static_cast<f64>(i));
    }
    p[n - 1] = stop;  // 端点强制精确，避免累计误差
    return out;
}

/// np.logspace 语义：base 的 [start_exp, stop_exp] 闭区间等距 n 个指数。
template <class T = f64>
[[nodiscard]] DataArray<T, 1> logspace(T start_exp, T stop_exp, std::size_t n, T base = to<T>(10)) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    if (n == 0) {
        return out;
    }
    const DataArray<T, 1> exps = linspace<T>(start_exp, stop_exp, n);
    T* p = out.mutable_data();
    const T* e = exps.data();
    for (std::size_t i = 0; i < n; ++i) {
        p[i] = static_cast<T>(std::pow(static_cast<f64>(base), static_cast<f64>(e[i])));
    }
    return out;
}

/// np.geomspace 语义：[start, stop] 上等比 n 个点，等价于 exp(linspace(log start, log stop))。
/// 端点异号或含 0 时无法取对数，返回错误（不静默产生 NaN）。
template <class T = f64>
[[nodiscard]] Result<DataArray<T, 1>> geomspace(T start, T stop, std::size_t n) {
    const f64 s = static_cast<f64>(start);
    const f64 t = static_cast<f64>(stop);
    if (n == 0) {
        return DataArray<T, 1>::create(Shape<1>{0});
    }
    if (s == 0.0 || t == 0.0 || (s < 0.0) != (t < 0.0)) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const DataArray<T, 1> exps = linspace<T>(static_cast<T>(std::log(std::fabs(s))),
                                             static_cast<T>(std::log(std::fabs(t))), n);
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{n});
    T* p = out.mutable_data();
    const T* e = exps.data();
    const f64 sign = (s < 0.0) ? -1.0 : 1.0;
    for (std::size_t i = 0; i < n; ++i) {
        p[i] = static_cast<T>(sign * std::exp(static_cast<f64>(e[i])));
    }
    p[0] = start;
    p[n - 1] = stop;
    return out;
}

}  // namespace termchart::data
