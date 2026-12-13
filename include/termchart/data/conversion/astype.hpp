#pragma once
// data/conversion/astype.hpp —— 数组级元素类型转换（对标 np.ndarray.astype）。
//
// 规范来源：data_layer_conventions v5.0
//   §19.1  窄化必须显式：astype<U> 就是「显式写出来」的那一步
//   §19.2  is_lossless 三态只判不拦；拦截交给 §20
//   §19.3  浮点 ↔ 浮点：默认 IEEE 传播（NaN 保持 NaN、inf 保持 inf）
//   §20    saturate_cast：能钳就钳（inf 有方向）、NaN 任何模式都失败
//   §21.1  白名单十种标量；Unit<N,S> 逐分量同规则
//   §24.8  分量级广播不得混入转换：Unit<N> ↔ Unit<N>，N 必须相等
//   §31.7  int ↔ float 互转必须一并处理 mask —— 见 conversion/mask_convert.hpp
//
// 三种语义（刻意不提供 C 风格回绕）：
//   astype<U>(a)            饱和：有限越界钳到 max/min、inf 按方向钳位；NaN 失败
//   astype<U>(a, Checked{}) 严格：inf 也失败；有限越界仍钳位（钳位是 §20 的本职）
//   astype<U, Checked>(a)   同上，模板标签版（与 add<Promote> 同构）
// 浮点→浮点不受 §20 约束：NaN/inf 原样传播（Checked 时按 §19.3 拦截）。
// 任一路径失败都返回 Unexpected 且不产出半成品数组。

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

/// 单元素转换：浮点→浮点走 IEEE 传播，其余组合走 §20 饱和规则。
template <class U, class T, bool Strict>
[[nodiscard]] constexpr Result<U> convert_element(const T& v) noexcept {
    constexpr bool float_to_float = std::is_floating_point_v<element_scalar_t<T>> &&
                                    std::is_floating_point_v<element_scalar_t<U>>;
    if constexpr (float_to_float) {
        if constexpr (Strict) {
            bool bad = false;
            if constexpr (is_unit_like_v<T>) {
                for (std::size_t k = 0; k < unit_n_of_v<T>; ++k) {
                    bad = bad || !std::isfinite(static_cast<f64>(v[k]));
                }
            } else {
                bad = !std::isfinite(static_cast<f64>(v));
            }
            if (bad) {
                return Unexpected{ErrorCode::InvalidArgument};
            }
        }
        return element_map<U>(v, [](auto x) { return x; });
    } else {
        if constexpr (Strict) {
            return saturate_cast<U>(v, Checked{});
        } else {
            return saturate_cast<U>(v);
        }
    }
}

template <class U, bool Strict, class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<U, Rank>> astype_impl(const DataArray<T, Rank>& a) {
    static_assert(is_unit_like_v<U> == is_unit_like_v<T>,
                  "astype 只做同形态元素转换（标量↔标量、Unit<N>↔Unit<N>）；"
                  "形态不同请显式拆分或打包元素，不要靠转换暗渡");
    static_assert(unit_n_of_v<U> == unit_n_of_v<T>,
                  "Unit 分量数不同不能 astype；需要广播请显式构造 Unit");

    if constexpr (std::is_same_v<U, T>) {
        // 同类型仍然是一次显式拷贝（NumPy astype 同样默认 copy）
        return a.clone();
    } else {
        DataArray<U, Rank> out = DataArray<U, Rank>::create(a.shape());
        if (out.size() == 0) {
            return out;
        }
        U* dst = out.mutable_data();
        const T* src = a.data();
        ErrorCode status = ErrorCode::Ok;
        for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
            if (status != ErrorCode::Ok) {
                return;
            }
            const auto r = convert_element<U, T, Strict>(src[off]);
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
}

}  // namespace detail

// ---------------------------------------------------------------------------
// 主入口
// ---------------------------------------------------------------------------
/// 元素类型转换（默认饱和语义，NaN 失败）。
template <class U, class Mode = void, class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<U, Rank>> astype(const DataArray<T, Rank>& a) {
    if constexpr (std::is_same_v<Mode, void>) {
        return detail::astype_impl<U, /*Strict=*/false>(a);
    } else {
        static_assert(std::is_same_v<Mode, Checked>,
                      "astype 的策略标签只有 Checked（饱和是默认行为，不需要标签）");
        return detail::astype_impl<U, /*Strict=*/true>(a);
    }
}

/// 对象版标签：astype&lt;U&gt;(a, Checked{})。
template <class U, class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<U, Rank>> astype(const DataArray<T, Rank>& a, Checked) {
    return detail::astype_impl<U, /*Strict=*/true>(a);
}

// ---------------------------------------------------------------------------
// 常用目标类型的便捷封装（绘图管线里最常走的两条：升 f64 / 落 i32）
// ---------------------------------------------------------------------------
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f32, Rank>> to_f32(const DataArray<T, Rank>& a) {
    return astype<f32>(a);
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<f64, Rank>> to_f64(const DataArray<T, Rank>& a) {
    return astype<f64>(a);
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<i32, Rank>> to_i32(const DataArray<T, Rank>& a) {
    return astype<i32>(a);
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<i64, Rank>> to_i64(const DataArray<T, Rank>& a) {
    return astype<i64>(a);
}

}  // namespace termchart::data
