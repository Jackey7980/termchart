#pragma once
// data/utils/data_algo_aux.hpp —— 逐元素遍历与元素级运算的内部骨架。
//
// 规范来源：data_layer_conventions v5.0
//   §24.8 分量级广播：Unit<1> 可扩到 Unit<N>，否则 N 必须相等
//   §30   连续性：一次性算完步长游标，循环体内不再解 shape
//   §8    禁止复刻 NumPy dtype 系统：分量处理靠 trait，不靠运行期分发
//
// 本头是内部实现，**不进 data.hpp 对外导出面**；上层 ufunc 只用这里的
// element_map / element_map2 与 cursor 遍历器，避免每个 ufunc 各写一套。

#include <cstddef>
#include <type_traits>

#include "termchart/data/core/dtype.hpp"
#include "termchart/data/core/shape_stride.hpp"

namespace termchart::data::detail {

// ---------------------------------------------------------------------------
// 标量规范化：C++ 内建标量 → 十种白名单 dtype 之一（字面量 int / double 也能直接参与运算）
// ---------------------------------------------------------------------------
template <class S>
struct norm_scalar {
    static constexpr bool f = std::is_floating_point_v<S>;
    static constexpr bool s = std::is_signed_v<S>;
    static constexpr std::size_t n = sizeof(S);
    using type = std::conditional_t<
        f, std::conditional_t<(n >= 8), f64, f32>,
        std::conditional_t<s, std::conditional_t<(n >= 8), i64, std::conditional_t<(n >= 4), i32, i16>>,
                           std::conditional_t<(n >= 8), u64, std::conditional_t<(n >= 4), u32, u16>>>>;
};

template <class S>
using norm_scalar_t = typename norm_scalar<S>::type;

template <class S>
[[nodiscard]] constexpr norm_scalar_t<S> norm_scalar_value(S v) noexcept {
    return static_cast<norm_scalar_t<S>>(v);
}

/// 标量实参判定：只有内建算术类型与 Unit 能走"数组×标量"路径。
template <class S>
inline constexpr bool is_scalar_arg_v = std::is_arithmetic_v<std::remove_cvref_t<S>> ||
                                       is_unit_like_v<std::remove_cvref_t<S>>;

// ---------------------------------------------------------------------------
// 轴降维：去掉 Rank 维中的 axis 维，得到 Rank-1 维 Shape/Stride
// （归约、排序等一切按轴操作共用的基础变换）
// ---------------------------------------------------------------------------
template <std::size_t Rank>
[[nodiscard]] constexpr Shape<(Rank > 1 ? Rank - 1 : 1)> axis_shape(const Shape<Rank>& s,
                                                                  std::size_t axis) noexcept {
    Shape<(Rank > 1 ? Rank - 1 : 1)> out{};
    std::size_t w = 0;
    for (std::size_t d = 0; d < Rank; ++d) {
        if (d != axis) {
            out[w++] = s[d];
        }
    }
    return out;
}

template <std::size_t Rank>
[[nodiscard]] constexpr Stride<(Rank > 1 ? Rank - 1 : 1)> axis_stride(const Stride<Rank>& s,
                                                                    std::size_t axis) noexcept {
    Stride<(Rank > 1 ? Rank - 1 : 1)> out{};
    std::size_t w = 0;
    for (std::size_t d = 0; d < Rank; ++d) {
        if (d != axis) {
            out[w++] = s[d];
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// 元素分量数：标量为 1，Unit<N,S> 为 N
// ---------------------------------------------------------------------------
template <class T>
inline constexpr std::size_t element_n_v = unit_n_of_v<T>;

/// 逐元素映射（一元）。Out 的分量数必须能由 In 得到（相等，或 In 为 1）。
template <class Out, class In, class F>
[[nodiscard]] constexpr Out element_map(const In& v, F&& f) noexcept {
    if constexpr (is_unit_like_v<Out>) {
        Out out{};
        for (std::size_t k = 0; k < element_n_v<Out>; ++k) {
            const std::size_t src = (element_n_v<In> == 1) ? 0 : k;
            out[k] = static_cast<element_scalar_t<Out>>(f(v[src]));
        }
        return out;
    } else {
        return static_cast<Out>(f(v));
    }
}

/// 逐元素映射（二元）。任一方为标量另一端为 Unit 时，标量应用到全部分量。
template <class Out, class A, class B, class F>
[[nodiscard]] constexpr Out element_map2(const A& a, const B& b, F&& f) noexcept {
    if constexpr (is_unit_like_v<Out>) {
        Out out{};
        for (std::size_t k = 0; k < element_n_v<Out>; ++k) {
            const std::size_t ia = (element_n_v<A> == 1) ? 0 : k;
            const std::size_t ib = (element_n_v<B> == 1) ? 0 : k;
            out[k] = static_cast<element_scalar_t<Out>>(f(a[ia], b[ib]));
        }
        return out;
    } else {
        return static_cast<Out>(f(a, b));
    }
}

// ---------------------------------------------------------------------------
// 步长游标遍历：调用方给出输出形状与各路步长，回调收到各路的当前线性偏移。
// 输出恒按行主序连续写（flat 索引直接从 0 递增），因此回调参数是
// (flat, off_a) / (flat, off_a, off_b)，写侧不需要再算偏移。
// ---------------------------------------------------------------------------
template <std::size_t Rank, class F>
constexpr void for_each_cursor1(const Shape<Rank>& shape, const Stride<Rank>& sa, F&& f) noexcept {
    const std::size_t n = shape.size();
    if (n == 0) {
        return;
    }
    std::size_t idx[kMaxRank]{};
    std::ptrdiff_t oa = 0;
    for (std::size_t flat = 0; flat < n; ++flat) {
        f(flat, oa);
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx[d];
            oa += sa[d];
            if (idx[d] < shape[d]) {
                break;
            }
            oa -= static_cast<std::ptrdiff_t>(idx[d]) * sa[d];
            idx[d] = 0;
        }
    }
}

template <std::size_t Rank, class F>
constexpr void for_each_cursor2(const Shape<Rank>& shape, const Stride<Rank>& sa, const Stride<Rank>& sb,
                                F&& f) noexcept {
    const std::size_t n = shape.size();
    if (n == 0) {
        return;
    }
    std::size_t idx[kMaxRank]{};
    std::ptrdiff_t oa = 0;
    std::ptrdiff_t ob = 0;
    for (std::size_t flat = 0; flat < n; ++flat) {
        f(flat, oa, ob);
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx[d];
            oa += sa[d];
            ob += sb[d];
            if (idx[d] < shape[d]) {
                break;
            }
            oa -= static_cast<std::ptrdiff_t>(idx[d]) * sa[d];
            ob -= static_cast<std::ptrdiff_t>(idx[d]) * sb[d];
            idx[d] = 0;
        }
    }
}

/// 某维在归约后是否保留：axis 命中即被压掉（keepdims 时补 1）。
template <std::size_t Rank>
[[nodiscard]] constexpr bool axis_hit(const Shape<Rank>& shape, std::size_t axis) noexcept {
    return axis < Rank && shape[axis] != 0;
}

}  // namespace termchart::data::detail
