#pragma once
// data/ops/where.hpp —— 条件三目选择。
//
// 规范来源：data_layer_conventions v5.0 §35.3（三路广播必须同时成功）、
// §24.3（不一致返回 Result）。语义与 np.where(cond, x, y) 一致。

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/ops/logic.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 三路广播：cond 为真取 x，否则取 y。
template <class C, class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, B>, Rank>> where(const DataArray<C, Rank>& cond,
                                                                  const DataArray<A, Rank>& x,
                                                                  const DataArray<B, Rank>& y) {
    using R = common_element_t<A, B>;
    const auto s1 = broadcast_shape(cond.shape(), x.shape());
    if (!s1) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const auto s2 = broadcast_shape(s1.value(), y.shape());
    if (!s2) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank>& shape = s2.value();

    DataArray<R, Rank> out = DataArray<R, Rank>::create(shape);
    if (out.size() == 0) {
        return out;
    }

    const Stride<Rank> sc = broadcast_stride(cond.shape(), cond.stride(), shape);
    const Stride<Rank> sx = broadcast_stride(x.shape(), x.stride(), shape);
    const Stride<Rank> sy = broadcast_stride(y.shape(), y.stride(), shape);

    R* dst = out.mutable_data();
    const C* pc = cond.data();
    const A* px = x.data();
    const B* py = y.data();

    // 三路步长同时推进：借用两路遍历器 + 手动维护第三路
    std::size_t idx[kMaxRank]{};
    std::ptrdiff_t oc = 0;
    std::ptrdiff_t ox = 0;
    std::ptrdiff_t oy = 0;
    for (std::size_t flat = 0; flat < out.size(); ++flat) {
        dst[flat] = detail::truthy(pc[oc]) ? detail::element_map<R>(px[ox], [](auto v) { return v; })
                                           : detail::element_map<R>(py[oy], [](auto v) { return v; });
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx[d];
            oc += sc[d];
            ox += sx[d];
            oy += sy[d];
            if (idx[d] < shape[d]) {
                break;
            }
            oc -= static_cast<std::ptrdiff_t>(idx[d]) * sc[d];
            ox -= static_cast<std::ptrdiff_t>(idx[d]) * sx[d];
            oy -= static_cast<std::ptrdiff_t>(idx[d]) * sy[d];
            idx[d] = 0;
        }
    }
    return out;
}

/// 标量版：cond 为真取 a，否则取 scalar。
template <class C, class A, class B, std::size_t Rank>
[[nodiscard]] Result<DataArray<common_element_t<A, detail::norm_scalar_t<B>>, Rank>> where(
    const DataArray<C, Rank>& cond, const DataArray<A, Rank>& a, B scalar) {
    using N = detail::norm_scalar_t<B>;
    using R = common_element_t<A, N>;
    const auto shp = broadcast_shape(cond.shape(), a.shape());
    if (!shp) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<R, Rank> out = DataArray<R, Rank>::create(shp.value());
    if (out.size() == 0) {
        return out;
    }
    const Stride<Rank> sc = broadcast_stride(cond.shape(), cond.stride(), shp.value());
    const Stride<Rank> sa = broadcast_stride(a.shape(), a.stride(), shp.value());
    const N sv = detail::norm_scalar_value(scalar);
    R* dst = out.mutable_data();
    const C* pc = cond.data();
    const A* pa = a.data();
    std::size_t idx[kMaxRank]{};
    std::ptrdiff_t oc = 0;
    std::ptrdiff_t oa = 0;
    for (std::size_t flat = 0; flat < out.size(); ++flat) {
        dst[flat] = detail::truthy(pc[oc]) ? detail::element_map2<R>(pa[oa], pa[oa], [](auto v, auto) { return v; })
                                           : static_cast<R>(sv);
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx[d];
            oc += sc[d];
            oa += sa[d];
            if (idx[d] < shp.value()[d]) {
                break;
            }
            oc -= static_cast<std::ptrdiff_t>(idx[d]) * sc[d];
            oa -= static_cast<std::ptrdiff_t>(idx[d]) * sa[d];
            idx[d] = 0;
        }
    }
    return out;
}

}  // namespace termchart::data
