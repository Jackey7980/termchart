#pragma once
// data/conversion/mask_convert.hpp —— 带有效性位图的类型转换。
//
// 规范来源：data_layer_conventions v5.0
//   §31.1  Unit / 标量「整体有值或整体无值」，不存在分量级部分缺失
//   §31.3  Data 层不承载逐格缺失；位图归系列层（Segment）持有
//   §31.7  int ↔ float 互转必须一并处理 mask，禁止把缺失位当 0；
//          to_float_nan() 是 §31.7 列出的三条「解决缺失」入口之一
//   §20    NaN 任何模式都失败 —— 因此缺失位**不参与转换**，直接写调用方给的占位值
//
// 这里只做「转换 + 位图沿用」，不定义 Masked 容器：位图归调用方持有，
// 转换后形状不变、位图原样继续有效。逆向（NaN → 位图）用 valid_from_nan。

#include <cmath>
#include <cstddef>
#include <limits>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/conversion/astype.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/core/mask.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

namespace detail {

/// 与元素形态对应的浮点元素：标量 → f64，Unit<N,S> → Unit<N,f64>。
template <class T>
struct float_element {
    using type = f64;
};
template <std::size_t N, class S>
struct float_element<termchart::math::vec::Unit<N, S>> {
    using type = termchart::math::vec::Unit<N, f64>;
};

template <class T>
using float_element_t = typename float_element<T>::type;

/// 逐分量 NaN 的占位元素（Unit 的每个分量都是 NaN）。
template <class U>
[[nodiscard]] U nan_element() noexcept {
    if constexpr (is_unit_like_v<U>) {
        U out{};
        for (std::size_t k = 0; k < unit_n_of_v<U>; ++k) {
            out[k] = std::numeric_limits<element_scalar_t<U>>::quiet_NaN();
        }
        return out;
    } else {
        return std::numeric_limits<U>::quiet_NaN();
    }
}

/// 元素整体是否含 NaN（Unit 任一分量 NaN 即整体无值，§31.1）。
template <class T>
[[nodiscard]] constexpr bool element_has_nan(const T& v) noexcept {
    if constexpr (is_unit_like_v<T>) {
        for (std::size_t k = 0; k < unit_n_of_v<T>; ++k) {
            if (std::isnan(static_cast<f64>(v[k]))) {
                return true;
            }
        }
        return false;
    } else {
        return std::isnan(static_cast<f64>(v));
    }
}

}  // namespace detail

// ---------------------------------------------------------------------------
// 转换 + 位图
// ---------------------------------------------------------------------------
/// 带位图的类型转换：无效位写 fill（不参与转换，故不会被 NaN 判死），
/// 有效位按 §20 饱和规则转换。fill 是显式的「缺失占位」，绝不静默当 0。
template <class U, class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<U, Rank>> astype_masked(const DataArray<T, Rank>& a, const Bitset& valid, U fill) {
    if (!valid.empty() && valid.size() < a.size()) {
        return Unexpected{ErrorCode::InvalidArgument};  // 位图必须覆盖整列（§31.7 硬约束）
    }
    static_assert(is_unit_like_v<U> == is_unit_like_v<T>,
                  "astype_masked 只做同形态元素转换；形态不同请显式拆分或打包");
    static_assert(unit_n_of_v<U> == unit_n_of_v<T>, "Unit 分量数不同不能 astype_masked");

    DataArray<U, Rank> out = DataArray<U, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    U* dst = out.mutable_data();
    const T* src = a.data();
    const bool all_valid = valid.empty();
    ErrorCode status = ErrorCode::Ok;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        if (status != ErrorCode::Ok) {
            return;
        }
        if (!all_valid && !valid.test(flat)) {
            dst[flat] = fill;
            return;
        }
        const auto r = detail::convert_element<U, T, /*Strict=*/false>(src[off]);
        if (!r) {
            status = r.error();
            return;
        }
        dst[flat] = r.value();
    });
    if (status != ErrorCode::Ok) {
        return Unexpected{status};
    }
    return out;
}

/// §31.7 的 to_float_nan：升格浮点 + NaN 标记缺失（空位图 = 全有效 = 纯升格）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<detail::float_element_t<T>, Rank>> to_float_nan(const DataArray<T, Rank>& a,
                                                                               const Bitset& valid) {
    using U = detail::float_element_t<T>;
    return astype_masked<U>(a, valid, detail::nan_element<U>());
}

/// NaN → 位图（`test(i) == true` 表示有效）。全有限时返回零成本空位图。
/// 整型元素没有 NaN 可用，逐格缺失属于系列层，这里编译期拒绝。
template <class T, std::size_t Rank>
[[nodiscard]] Result<Bitset> valid_from_nan(const DataArray<T, Rank>& a) {
    static_assert(std::is_floating_point_v<element_scalar_t<T>>,
                  "valid_from_nan 只接受浮点元素；整型缺失必须由系列层的 Bitset 承载（§31.6）");
    const std::size_t n = a.size();
    if (n == 0) {
        return Bitset{};
    }
    const T* src = a.data();
    bool any_nan = false;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (!any_nan && detail::element_has_nan(src[off])) {
            any_nan = true;
        }
    });
    if (!any_nan) {
        return Bitset{};
    }
    Bitset bits(n, /*init_valid=*/true);
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        if (detail::element_has_nan(src[off])) {
            bits.set(flat, false);
        }
    });
    return bits;
}

}  // namespace termchart::data
