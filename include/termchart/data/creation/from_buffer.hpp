#pragma once
// data/creation/from_buffer.hpp —— 把外部内存包成视图（零拷贝）。
//
// 规范来源：data_layer_conventions v5.0 §14.1（borrow：库不释放、生命周期由调用方保证）、
// §14.2（share）、§22.5（只读视图不可写，写前必须 clone）。
// 用途：对接粒子缓冲、传感器缓冲、图表层已有的连续点数组。

#include <cstddef>
#include <span>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 可写借用：按行主序解读外部内存。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> from_buffer(T* p, Shape<Rank> shape) noexcept {
    return DataArray<T, Rank>::borrow(p, shape, row_major_stride(shape));
}

/// 只读借用。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> from_buffer(const T* p, Shape<Rank> shape) noexcept {
    return DataArray<T, Rank>::borrow(p, shape, row_major_stride(shape));
}

/// span 版：元素个数必须与 shape 一致，否则拒绝（避免"看着对、其实越界"）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> from_buffer(std::span<T> buf, Shape<Rank> shape) noexcept {
    if (buf.size() != shape.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return DataArray<T, Rank>::borrow(buf.data(), shape, row_major_stride(shape));
}

template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> from_buffer(std::span<const T> buf, Shape<Rank> shape) noexcept {
    if (buf.size() != shape.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return DataArray<T, Rank>::borrow(buf.data(), shape, row_major_stride(shape));
}

/// 带步长的借用：列优先（转置过的外部缓冲）、跨步采样都能直接包。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> from_buffer(T* p, Shape<Rank> shape, Stride<Rank> stride) noexcept {
    return DataArray<T, Rank>::borrow(p, shape, stride);
}

template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, Rank> from_buffer(const T* p, Shape<Rank> shape, Stride<Rank> stride) noexcept {
    return DataArray<T, Rank>::borrow(p, shape, stride);
}

}  // namespace termchart::data
