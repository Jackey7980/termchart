#pragma once
// data/ops/binary.hpp —— 二元 ufunc（含标量重载与广播）。
//
// 规范来源：data_layer_conventions v5.0
//   §18    通分由 common_element_t 在编译期给出（整数按位宽、浮点分档）
//   §24.8  分量级广播：Unit<1> 可扩，否则 N 必须相等
//   §30    标量左/右乘单独走 scalar 路径，绕过完整广播（无失败路径 → 返回裸数组）
//   §25.4  整数除零返回 InvalidArgument；浮点除零按 IEEE（inf/NaN）
//   §35.3  形状广播失败返回 InvalidArgument
//
// 重载集约束：标量重载必须被 is_scalar_arg_v 挡住，否则 DataArray 会按值绑定到
// B scalar 上，进而实例化 norm_scalar<DataArray>（sizeof 无意义 → 通分断言爆炸）。

#include <cmath>
#include <cstddef>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace detail {

// 标量规范化（norm_scalar / norm_scalar_t / norm_scalar_value / is_scalar_arg_v）已下沉到
// data_algo_aux.hpp：一切"数组×标量"的 ufunc（binary / clip / where …）共用同一套通分规则。

/// 二元数组路径：形状广播 → 新 own 数组。
template <class A, class B, std::size_t Rank, class F>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> binary_apply(const DataArray<A, Rank>& a,
                                                                          const DataArray<B, Rank>& b, F&& f) {
    using R = common_element_t<A, B>;
    const auto shp = broadcast_shape(a.shape(), b.shape());
    if (!shp) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<R, Rank> out = DataArray<R, Rank>::create(shp.value());
    if (out.size() == 0) {
        return out;
    }
    const Stride<Rank> sa = broadcast_stride(a.shape(), a.stride(), shp.value());
    const Stride<Rank> sb = broadcast_stride(b.shape(), b.stride(), shp.value());
    R* dst = out.mutable_data();
    const A* pa = a.data();
    const B* pb = b.data();
    for_each_cursor2(shp.value(), sa, sb, [&](std::size_t flat, std::ptrdiff_t oa, std::ptrdiff_t ob) {
        dst[flat] = element_map2<R>(pa[oa], pb[ob], f);
    });
    return out;
}

/// 标量路径（左标量 / 右标量都收敛到这里，由调用方决定实参顺序）。
template <class A, class S, std::size_t Rank, class F>
[[nodiscard]] DataArray<common_element_t<A, norm_scalar_t<S>>, Rank> binary_apply_scalar(const DataArray<A, Rank>& a,
                                                                                        S scalar, F&& f) {
    using N = norm_scalar_t<S>;
    using R = common_element_t<A, N>;
    const N sv = norm_scalar_value(scalar);
    DataArray<R, Rank> out = DataArray<R, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    R* dst = out.mutable_data();
    const A* src = a.data();
    for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = element_map2<R>(src[off], sv, f);
    });
    return out;
}

/// 整数除零预检：整表看右操作数（已按广播展开）是否存在 0。
template <class B, std::size_t Rank>
[[nodiscard]] bool has_zero_divisor(const DataArray<B, Rank>& b) {
    const B* pb = b.data();
    bool bad = false;
    for_each_cursor1(b.shape(), b.stride(), [&](std::size_t, std::ptrdiff_t ob) {
        if (pb[ob] == B{0}) {
            bad = true;
        }
    });
    return bad;
}

}  // namespace detail

// ---------------------------------------------------------------------------
// 加减乘
// ---------------------------------------------------------------------------
template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> add(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) { return x + y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank> add(const DataArray<A, Rank>& a,
                                                                               B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return x + y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<A>
[[nodiscard]] DataArray<common_element_t<detail::norm_scalar_t<A>, B>, Rank> add(A scalar,
                                                                               const DataArray<B, Rank>& b) {
    return detail::binary_apply_scalar(b, scalar, [](auto x, auto y) { return y + x; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> sub(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) { return x - y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank> sub(const DataArray<A, Rank>& a,
                                                                               B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return x - y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<A>
[[nodiscard]] DataArray<common_element_t<detail::norm_scalar_t<A>, B>, Rank> sub(A scalar,
                                                                               const DataArray<B, Rank>& b) {
    return detail::binary_apply_scalar(b, scalar, [](auto x, auto y) { return y - x; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> mul(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) { return x * y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank> mul(const DataArray<A, Rank>& a,
                                                                               B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return x * y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<A>
[[nodiscard]] DataArray<common_element_t<detail::norm_scalar_t<A>, B>, Rank> mul(A scalar,
                                                                               const DataArray<B, Rank>& b) {
    return detail::binary_apply_scalar(b, scalar, [](auto x, auto y) { return y * x; });
}

// ---------------------------------------------------------------------------
// 除法：整数除零检查（§25.4），浮点走 IEEE
// ---------------------------------------------------------------------------
template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> div(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    using S = element_scalar_t<common_element_t<A, B>>;
    if constexpr (!std::is_floating_point_v<S>) {
        if (detail::has_zero_divisor(b)) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
    }
    return detail::binary_apply(a, b, [](auto x, auto y) { return x / y; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] Result<DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank>> div(const DataArray<A, Rank>& a,
                                                                                        B scalar) {
    using S = element_scalar_t<common_element_t<A, detail::norm_scalar_t<B>>>;
    if constexpr (!std::is_floating_point_v<S>) {
        if (detail::norm_scalar_value(scalar) == 0) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
    }
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return x / y; });
}

// ---------------------------------------------------------------------------
// 取模 / 幂 / 取大取小
// ---------------------------------------------------------------------------
template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> mod(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) {
        using R = std::decay_t<decltype(x)>;
        if constexpr (std::is_floating_point_v<R>) {
            return static_cast<R>(std::fmod(static_cast<f64>(x), static_cast<f64>(y)));
        } else {
            return static_cast<R>(x % y);
        }
    });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank>> mod(const DataArray<A, Rank>& a,
                                                                                       B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) {
        using R = std::decay_t<decltype(x)>;
        if constexpr (std::is_floating_point_v<R>) {
            return static_cast<R>(std::fmod(static_cast<f64>(x), static_cast<f64>(y)));
        } else {
            return static_cast<R>(x % y);
        }
    });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> pow(const DataArray<A, Rank>& a,
                                                                const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) {
        using R = std::decay_t<decltype(x)>;
        if constexpr (std::is_floating_point_v<R>) {
            return static_cast<R>(std::pow(static_cast<f64>(x), static_cast<f64>(y)));
        } else {
            R acc = 1;
            for (R i = 0; i < static_cast<R>(y); ++i) {
                acc = static_cast<R>(acc * x);
            }
            return acc;
        }
    });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank>> pow(const DataArray<A, Rank>& a,
                                                                                       B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) {
        using R = std::decay_t<decltype(x)>;
        if constexpr (std::is_floating_point_v<R>) {
            return static_cast<R>(std::pow(static_cast<f64>(x), static_cast<f64>(y)));
        } else {
            R acc = 1;
            for (R i = 0; i < static_cast<R>(y); ++i) {
                acc = static_cast<R>(acc * x);
            }
            return acc;
        }
    });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> maximum(const DataArray<A, Rank>& a,
                                                                    const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) { return x < y ? y : x; });
}

template <class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> minimum(const DataArray<A, Rank>& a,
                                                                    const DataArray<B, Rank>& b) {
    return detail::binary_apply(a, b, [](auto x, auto y) { return y < x ? y : x; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank> maximum(const DataArray<A, Rank>& a,
                                                                                   B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return x < y ? y : x; });
}

template <class A, class B, std::size_t Rank>
    requires detail::is_scalar_arg_v<B>
[[nodiscard]] DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank> minimum(const DataArray<A, Rank>& a,
                                                                                   B scalar) {
    return detail::binary_apply_scalar(a, scalar, [](auto x, auto y) { return y < x ? y : x; });
}

}  // namespace termchart::data
