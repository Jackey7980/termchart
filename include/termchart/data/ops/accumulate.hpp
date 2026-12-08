#pragma once
// data/ops/accumulate.hpp —— 累积归约（cumsum / cumprod / cummax / cummin）。
//
// 规范来源：data_layer_conventions v5.0
//   §26.6  累积运算保持原形状、保持行主序；必然产生新缓冲 → 返回 own 数组
//   §30    输入/输出两路步长一次算完，内层只做 base + step*k

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/ops/reduce.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 扁平累积和（按行主序，结果一维）。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> cumsum_flat(const DataArray<T, Rank>& a) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{a.size()});
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    T acc{};
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        acc = acc + src[off];
        dst[flat] = acc;
    });
    return out;
}

/// 扁平累积积。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> cumprod_flat(const DataArray<T, Rank>& a) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{a.size()});
    if (out.size() == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = a.data();
    T acc = to<T>(1);
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        acc = acc * src[off];
        dst[flat] = acc;
    });
    return out;
}

namespace detail {

/// 沿轴累积的统一骨架：Init 给初值，Step 更新累加器。
template <class T, std::size_t Rank, class Init, class Step>
[[nodiscard]] Result<DataArray<T, Rank>> accumulate_axis(const DataArray<T, Rank>& a, std::size_t axis, Init&& init,
                                                         Step&& step) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t ain = a.stride()[axis];
    const std::ptrdiff_t aout = out.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();

    const Shape<Rank - 1> oshape = axis_shape(a.shape(), axis);
    const Stride<Rank - 1> sin = axis_stride(a.stride(), axis);
    const Stride<Rank - 1> sout = axis_stride(out.stride(), axis);

    for_each_cursor2(oshape, sin, sout, [&](std::size_t, std::ptrdiff_t off_in, std::ptrdiff_t off_out) {
        T acc = init();
        for (std::size_t k = 0; k < n; ++k) {
            const std::ptrdiff_t ki = off_in + ain * static_cast<std::ptrdiff_t>(k);
            const std::ptrdiff_t ko = off_out + aout * static_cast<std::ptrdiff_t>(k);
            acc = step(acc, src[ki]);
            dst[ko] = acc;
        }
    });
    return out;
}

}  // namespace detail

/// 沿轴累积和。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank>> cumsum(const DataArray<T, Rank>& a, std::size_t axis) {
    return detail::accumulate_axis(a, axis, [] { return T{}; }, [](T acc, T v) { return acc + v; });
}

/// 沿轴累积积。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank>> cumprod(const DataArray<T, Rank>& a, std::size_t axis) {
    return detail::accumulate_axis(a, axis, [] { return to<T>(1); }, [](T acc, T v) { return acc * v; });
}

/// 沿轴累积最大（首个元素作为初值，用 -inf 语义由第一次赋值完成）。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank>> cummax(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t ain = a.stride()[axis];
    const std::ptrdiff_t aout = out.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> sin = detail::axis_stride(a.stride(), axis);
    const Stride<Rank - 1> sout = detail::axis_stride(out.stride(), axis);
    detail::for_each_cursor2(oshape, sin, sout, [&](std::size_t, std::ptrdiff_t oi, std::ptrdiff_t oo) {
        T acc = src[oi];
        dst[oo] = acc;
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[oi + ain * static_cast<std::ptrdiff_t>(k)];
            if (acc < v) {
                acc = v;
            }
            dst[oo + aout * static_cast<std::ptrdiff_t>(k)] = acc;
        }
    });
    return out;
}

/// 沿轴累积最小。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank>> cummin(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(a.shape());
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t ain = a.stride()[axis];
    const std::ptrdiff_t aout = out.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> sin = detail::axis_stride(a.stride(), axis);
    const Stride<Rank - 1> sout = detail::axis_stride(out.stride(), axis);
    detail::for_each_cursor2(oshape, sin, sout, [&](std::size_t, std::ptrdiff_t oi, std::ptrdiff_t oo) {
        T acc = src[oi];
        dst[oo] = acc;
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[oi + ain * static_cast<std::ptrdiff_t>(k)];
            if (v < acc) {
                acc = v;
            }
            dst[oo + aout * static_cast<std::ptrdiff_t>(k)] = acc;
        }
    });
    return out;
}

}  // namespace termchart::data
