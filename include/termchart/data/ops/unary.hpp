#pragma once
// data/ops/unary.hpp —— 一元 ufunc。
//
// 规范来源：data_layer_conventions v5.0
//   §25.1  逐元素求值，不引入新的类型提升（同类型进出）
//   §25.2  浮点定义域外不拦截：sqrt(-1) → NaN、log(0) → -inf（由 IEEE 决定）
//   §25.3  整型只开放有整数语义的函数（abs/neg/sign），其余编译期拒绝
//   §24.8  Unit 元素逐分量求值
//
// 与 L04 结构文档一致：数值计算转发 L03 标量数学函数；此处用 std:: 同名函数，
// 语义完全相同（L03 的标量层同样是 IEEE 语义薄包装），避免 data 层为三角函数
// 多经一层间接调用。

#include <cmath>
#include <cstddef>
#include <type_traits>

#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

/// 一元 ufunc 的统一骨架：新 own 数组 + 逐元素映射。
template <class T, std::size_t Rank, class F>
[[nodiscard]] DataArray<T, Rank> unary_apply(const DataArray<T, Rank>& a, F&& f) {
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = element_map<T>(src[off], f);
    });
    return out;
}

}  // namespace detail

// ---------------------------------------------------------------------------
// 整型 / 浮点都合法
// ---------------------------------------------------------------------------
/// 绝对值（无符号类型直接返回原值）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> abs(const DataArray<T, Rank>& a) {
    return detail::unary_apply(a, [](auto v) {
        using S = decltype(v);
        if constexpr (std::is_unsigned_v<S>) {
            return v;
        } else {
            return static_cast<S>(v < S{0} ? -v : v);
        }
    });
}

/// 取负。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> neg(const DataArray<T, Rank>& a) {
    return detail::unary_apply(a, [](auto v) { return static_cast<decltype(v)>(-v); });
}

/// 符号：-1 / 0 / +1（无符号恒返回 0 或 1）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> sign(const DataArray<T, Rank>& a) {
    return detail::unary_apply(a, [](auto v) {
        using S = decltype(v);
        if constexpr (std::is_unsigned_v<S>) {
            return static_cast<S>(v > S{0} ? 1 : 0);
        } else {
            return static_cast<S>((v > S{0}) - (v < S{0}));
        }
    });
}

/// 逐元素钳位到 [lo, hi]（等价 L03 的 clamp）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> clamp(const DataArray<T, Rank>& a, T lo, T hi) {
    return detail::unary_apply(a, [lo, hi](auto v) {
        using S = decltype(v);
        return static_cast<S>(v < lo ? lo : (v > hi ? hi : v));
    });
}

/// 平方（整型/浮点都合法）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> square(const DataArray<T, Rank>& a) {
    return detail::unary_apply(a, [](auto v) { return static_cast<decltype(v)>(v * v); });
}

// ---------------------------------------------------------------------------
// 仅浮点（§25.3）：整型调用会在编译期拒绝并给出可读信息
// ---------------------------------------------------------------------------
#define TERMCHART_DATA_FLOAT_ONLY_UNARY(NAME, EXPR)                                                  \
    template <class T, std::size_t Rank>                                                             \
    [[nodiscard]] DataArray<T, Rank> NAME(const DataArray<T, Rank>& a) {                             \
        static_assert(std::is_floating_point_v<element_scalar_t<T>>,                                 \
                      #NAME " 只接受浮点元素；整型请先 astype 到 f32/f64（§25.3）");                 \
        return detail::unary_apply(a, [](auto v) { return static_cast<decltype(v)>(EXPR); });        \
    }

TERMCHART_DATA_FLOAT_ONLY_UNARY(sqrt, std::sqrt(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(cbrt, std::cbrt(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(exp, std::exp(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(expm1, std::expm1(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(log, std::log(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(log2, std::log2(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(log10, std::log10(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(sin, std::sin(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(cos, std::cos(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(tan, std::tan(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(asin, std::asin(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(acos, std::acos(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(atan, std::atan(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(sinh, std::sinh(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(cosh, std::cosh(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(tanh, std::tanh(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(floor, std::floor(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(ceil, std::ceil(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(trunc, std::trunc(static_cast<f64>(v)))
TERMCHART_DATA_FLOAT_ONLY_UNARY(round, std::nearbyint(static_cast<f64>(v)))

#undef TERMCHART_DATA_FLOAT_ONLY_UNARY

// ---------------------------------------------------------------------------
// 谓词：返回 bool 数组（不参与通分，也不进 DataArray 的标量白名单）
// ---------------------------------------------------------------------------
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<bool, Rank> isnan(const DataArray<T, Rank>& a) {
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    bool* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = is_nan(src[off]);
    });
    return out;
}

template <class T, std::size_t Rank>
[[nodiscard]] DataArray<bool, Rank> isinf(const DataArray<T, Rank>& a) {
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    bool* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = is_inf(src[off]);
    });
    return out;
}

template <class T, std::size_t Rank>
[[nodiscard]] DataArray<bool, Rank> isfinite(const DataArray<T, Rank>& a) {
    DataArray<bool, Rank> out = DataArray<bool, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    bool* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = is_finite(src[off]);
    });
    return out;
}

}  // namespace termchart::data
