#pragma once
// data/ops/clip.hpp —— 元素钳位。
//
// 规范来源：data_layer_conventions v5.0
//   §25.6  钳位不改变元素类型；上下界按通分后的类型比较
//   §19.4  NaN 传播：NaN 参与钳位仍得 NaN（不把 NaN 洗成边界值）
// 内部转发 L03 的 clamp 语义（min/max 组合），不重写比较逻辑。

#include <cmath>
#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 标量上下界：a 中每个元素被夹到 [lo, hi]。
template <class T, class L, class H, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> clip(const DataArray<T, Rank>& a, L lo, H hi) {
    using Q = common_scalar_t<common_scalar_t<element_scalar_t<T>, detail::norm_scalar_t<L>>,
                              detail::norm_scalar_t<H>>;
    const Q qlo = static_cast<Q>(lo);
    const Q qhi = static_cast<Q>(hi);
    if (qlo > qhi) {
        return Unexpected{ErrorCode::InvalidArgument};  // 上下界颠倒属于调用方错误
    }

    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        dst[flat] = detail::element_map<T>(src[off], [qlo, qhi](auto v) {
            using S = decltype(v);
            if constexpr (std::is_floating_point_v<S>) {
                if (std::isnan(static_cast<f64>(v))) {
                    return v;  // NaN 原样传播
                }
            }
            const Q c = static_cast<Q>(v);
            const Q clamped = c < qlo ? qlo : (c > qhi ? qhi : c);
            return static_cast<S>(clamped);
        });
    });
    return out;
}

/// 数组上下界（逐元素），支持广播。
template <class T, class L, class H, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> clip(const DataArray<T, Rank>& a, const DataArray<L, Rank>& lo,
                                             const DataArray<H, Rank>& hi) {
    const auto s1 = broadcast_shape(a.shape(), lo.shape());
    if (!s1) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const auto s2 = broadcast_shape(s1.value(), hi.shape());
    if (!s2) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank>& shape = s2.value();
    const Stride<Rank> sa = broadcast_stride(a.shape(), a.stride(), shape);
    const Stride<Rank> sl = broadcast_stride(lo.shape(), lo.stride(), shape);
    const Stride<Rank> sh = broadcast_stride(hi.shape(), hi.stride(), shape);

    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* pa = a.data();
    const L* pl = lo.data();
    const H* ph = hi.data();
    std::size_t idx[kMaxRank]{};
    std::ptrdiff_t oa = 0;
    std::ptrdiff_t ol = 0;
    std::ptrdiff_t oh = 0;
    for (std::size_t flat = 0; flat < out.size(); ++flat) {
        const auto l = pl[ol];
        const auto h = ph[oh];
        if (l > h) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
        dst[flat] = detail::element_map<T>(pa[oa], [l, h](auto v) {
            using S = decltype(v);
            if constexpr (std::is_floating_point_v<S>) {
                if (std::isnan(static_cast<f64>(v))) {
                    return v;
                }
            }
            return v < static_cast<S>(l) ? static_cast<S>(l) : (v > static_cast<S>(h) ? static_cast<S>(h) : v);
        });
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx[d];
            oa += sa[d];
            ol += sl[d];
            oh += sh[d];
            if (idx[d] < shape[d]) {
                break;
            }
            oa -= static_cast<std::ptrdiff_t>(idx[d]) * sa[d];
            ol -= static_cast<std::ptrdiff_t>(idx[d]) * sl[d];
            oh -= static_cast<std::ptrdiff_t>(idx[d]) * sh[d];
            idx[d] = 0;
        }
    }
    return out;
}

}  // namespace termchart::data
