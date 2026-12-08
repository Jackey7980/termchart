#pragma once
// data/ops/reduce.hpp —— 归约（全归约与沿轴归约）。
//
// 规范来源：data_layer_conventions v5.0
//   §26.1  归约顺序固定为行主序累加（结果可复现，不做并行重排）
//   §26.2  空数组：sum/prod 为单位元 0/1；min/max/mean/var 返回 InvalidArgument
//   §26.3  axis 为运行期参数，输出秩在编译期固定为 Rank-1
//   §26.4  方差/标准差返回 f64，ddof 默认 0（总体），与 NumPy 一致
//   §26.5  argmin/argmax 返回 i64，并列取第一个

#include <cmath>
#include <cstddef>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

// 轴降维工具（detail::axis_shape / detail::axis_stride）已下沉到 data_algo_aux.hpp，
// 供 reduce / sort / 其它按轴操作的头共用，避免"靠间接包含才能编译"。

// ===========================================================================
// 全归约
// ===========================================================================
template <class T, std::size_t Rank>
[[nodiscard]] T sum(const DataArray<T, Rank>& a) {
    static_assert(!is_unit_like_v<T>, "Unit 元素请用 linalg 的范数入口，不做标量归约");
    T acc{};
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) { acc = acc + src[off]; });
    return acc;
}

template <class T, std::size_t Rank>
[[nodiscard]] T prod(const DataArray<T, Rank>& a) {
    static_assert(!is_unit_like_v<T>, "Unit 元素请用 linalg 的范数入口");
    T acc = to<T>(1);
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) { acc = acc * src[off]; });
    return acc;
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> mean(const DataArray<T, Rank>& a) {
    if (a.size() == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    f64 acc = 0.0;
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(),
                             [&](std::size_t, std::ptrdiff_t off) { acc += static_cast<f64>(src[off]); });
    return acc / static_cast<f64>(a.size());
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> var(const DataArray<T, Rank>& a, std::size_t ddof = 0) {
    if (a.size() == 0 || a.size() <= ddof) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const auto m = mean(a);
    if (!m) {
        return Unexpected{m.error()};
    }
    const f64 mu = m.value();
    f64 acc = 0.0;
    const T* src = a.data();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        const f64 d = static_cast<f64>(src[off]) - mu;
        acc += d * d;
    });
    return acc / static_cast<f64>(a.size() - ddof);
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<f64> std_dev(const DataArray<T, Rank>& a, std::size_t ddof = 0) {
    const auto v = var(a, ddof);
    if (!v) {
        return Unexpected{v.error()};
    }
    return std::sqrt(v.value());
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<T> min(const DataArray<T, Rank>& a) {
    if (a.size() == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const T* src = a.data();
    T acc = src[0];
    bool first = true;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (first) {
            first = false;
            return;
        }
        if (src[off] < acc) {
            acc = src[off];
        }
    });
    return acc;
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<T> max(const DataArray<T, Rank>& a) {
    if (a.size() == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const T* src = a.data();
    T acc = src[0];
    bool first = true;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (first) {
            first = false;
            return;
        }
        if (acc < src[off]) {
            acc = src[off];
        }
    });
    return acc;
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<i64> argmin(const DataArray<T, Rank>& a) {
    if (a.size() == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const T* src = a.data();
    T best = src[0];
    i64 best_i = 0;
    i64 flat = 0;
    bool first = true;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (first) {
            first = false;
            ++flat;
            return;
        }
        if (src[off] < best) {
            best = src[off];
            best_i = flat;
        }
        ++flat;
    });
    return best_i;
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<i64> argmax(const DataArray<T, Rank>& a) {
    if (a.size() == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const T* src = a.data();
    T best = src[0];
    i64 best_i = 0;
    i64 flat = 0;
    bool first = true;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (first) {
            first = false;
            ++flat;
            return;
        }
        if (best < src[off]) {
            best = src[off];
            best_i = flat;
        }
        ++flat;
    });
    return best_i;
}

// ===========================================================================
// 沿轴归约（Rank>=2；一维请直接用上面的全归约）
// ===========================================================================
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> sum(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<T, Rank - 1> out = DataArray<T, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T acc{};
        for (std::size_t k = 0; k < n; ++k) {
            acc = acc + src[off + astep * static_cast<std::ptrdiff_t>(k)];
        }
        dst[flat] = acc;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> prod(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<T, Rank - 1> out = DataArray<T, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T acc = to<T>(1);
        for (std::size_t k = 0; k < n; ++k) {
            acc = acc * src[off + astep * static_cast<std::ptrdiff_t>(k)];
        }
        dst[flat] = acc;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<f64, Rank - 1>> mean(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const std::size_t n = a.shape()[axis];
    if (n == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<f64, Rank - 1> out = DataArray<f64, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    f64* dst = out.mutable_data();
    const f64 inv = 1.0 / static_cast<f64>(n);
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        f64 acc = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
            acc += static_cast<f64>(src[off + astep * static_cast<std::ptrdiff_t>(k)]);
        }
        dst[flat] = acc * inv;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<f64, Rank - 1>> var(const DataArray<T, Rank>& a, std::size_t axis,
                                                   std::size_t ddof = 0) {
    if (axis >= Rank) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const std::size_t n = a.shape()[axis];
    if (n == 0 || n <= ddof) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<f64, Rank - 1> out = DataArray<f64, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    f64* dst = out.mutable_data();
    const f64 inv = 1.0 / static_cast<f64>(n - ddof);
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        f64 s = 0.0;
        const std::ptrdiff_t base = off;
        for (std::size_t k = 0; k < n; ++k) {
            s += static_cast<f64>(src[base + astep * static_cast<std::ptrdiff_t>(k)]);
        }
        const f64 mu = s / static_cast<f64>(n);
        f64 m2 = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
            const f64 d = static_cast<f64>(src[base + astep * static_cast<std::ptrdiff_t>(k)]) - mu;
            m2 += d * d;
        }
        dst[flat] = m2 * inv;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<f64, Rank - 1>> std_dev(const DataArray<T, Rank>& a, std::size_t axis,
                                                       std::size_t ddof = 0) {
    const auto v = var(a, axis, ddof);
    if (!v) {
        return Unexpected{v.error()};
    }
    const DataArray<f64, Rank - 1>& src = v.value();
    DataArray<f64, Rank - 1> out = DataArray<f64, Rank - 1>::create(src.shape());
    if (out.size() == 0) {
        return out;
    }
    const f64* p = src.data();
    f64* dst = out.mutable_data();
    detail::for_each_cursor1(src.shape(), src.stride(),
                             [&](std::size_t flat, std::ptrdiff_t off) { dst[flat] = std::sqrt(p[off]); });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> min(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<T, Rank - 1> out = DataArray<T, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T acc = src[off];
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[off + astep * static_cast<std::ptrdiff_t>(k)];
            if (v < acc) {
                acc = v;
            }
        }
        dst[flat] = acc;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> max(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<T, Rank - 1> out = DataArray<T, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    T* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T acc = src[off];
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[off + astep * static_cast<std::ptrdiff_t>(k)];
            if (acc < v) {
                acc = v;
            }
        }
        dst[flat] = acc;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<i64, Rank - 1>> argmin(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<i64, Rank - 1> out = DataArray<i64, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    i64* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T best = src[off];
        i64 at = 0;
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[off + astep * static_cast<std::ptrdiff_t>(k)];
            if (v < best) {
                best = v;
                at = static_cast<i64>(k);
            }
        }
        dst[flat] = at;
    });
    return out;
}

template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<i64, Rank - 1>> argmax(const DataArray<T, Rank>& a, std::size_t axis) {
    if (axis >= Rank || a.shape()[axis] == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const Shape<Rank - 1> oshape = detail::axis_shape(a.shape(), axis);
    const Stride<Rank - 1> istr = detail::axis_stride(a.stride(), axis);
    DataArray<i64, Rank - 1> out = DataArray<i64, Rank - 1>::create(oshape);
    if (out.size() == 0) {
        return out;
    }
    const std::size_t n = a.shape()[axis];
    const std::ptrdiff_t astep = a.stride()[axis];
    const T* src = a.data();
    i64* dst = out.mutable_data();
    detail::for_each_cursor1(oshape, istr, [&](std::size_t flat, std::ptrdiff_t off) {
        T best = src[off];
        i64 at = 0;
        for (std::size_t k = 1; k < n; ++k) {
            const T v = src[off + astep * static_cast<std::ptrdiff_t>(k)];
            if (best < v) {
                best = v;
                at = static_cast<i64>(k);
            }
        }
        dst[flat] = at;
    });
    return out;
}

}  // namespace termchart::data
