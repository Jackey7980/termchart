#pragma once
// data/indexing/indexing.hpp —— 视图索引调度。
//
// 规范来源：data_layer_conventions v5.0
//   §23.2  切片一律返回视图（共享 buffer + 偏移 + 步长），不拷贝
//   §23.4  秩在编译期固定：压维用 drop_axis，增维用 insert_axis，不做运行期变秩
//   §24.3  越界 / 非法 spec 返回 Result
//
// 布尔掩码索引与花式索引必然产生新形状，因此它们不走视图，走 take()（见 take_put.hpp）。

#include <cstddef>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/indexing/slice_spec.hpp"

namespace termchart::data {

/// 多维切片视图：specs 个数必须等于 Rank；每个 spec 只能是 Slice（Ellipsis 视作整维）。
/// 整数索引请用 drop_axis（它改变秩）。
template <class T, std::size_t Rank, class... Specs>
    requires(sizeof...(Specs) == Rank)
[[nodiscard]] Result<DataArray<T, Rank>> subview(const DataArray<T, Rank>& arr, Specs... specs) noexcept {
    const SliceSpec list[Rank] = {specs...};
    NormalizedSlice norm[kMaxRank]{};
    std::ptrdiff_t offset = 0;
    Shape<Rank> shape{};
    Stride<Rank> stride{};

    for (std::size_t d = 0; d < Rank; ++d) {
        const SliceSpec spec = list[d].is_ellipsis() ? all() : list[d];
        if (!spec.is_slice()) {
            return Unexpected{ErrorCode::InvalidArgument};  // 压维/增维请用专门入口
        }
        const auto n = normalize(spec, arr.shape()[d]);
        if (!n) {
            return Unexpected{n.error()};
        }
        norm[d] = n.value();
        shape[d] = norm[d].count;
        stride[d] = arr.stride()[d] * norm[d].step;
        offset += arr.stride()[d] * norm[d].start;
    }

    return DataArray<T, Rank>::share(arr.buffer(), shape, stride, arr.offset() + offset);
}

/// 压掉一维：Dim 维取第 i 个，其余维保持原顺序（编译期降秩）。
/// Rank==1 时退化为取单元素（返回 T）。
template <std::size_t Dim, class T, std::size_t Rank>
[[nodiscard]] auto drop_axis(const DataArray<T, Rank>& arr, std::ptrdiff_t i) noexcept
    -> std::conditional_t<(Rank == 1), Result<T>, Result<DataArray<T, (Rank > 1 ? Rank - 1 : 1)>>> {
    static_assert(Dim < Rank, "drop_axis 的 Dim 必须小于数组秩");
    if constexpr (Rank == 1) {
        if (i < 0) {
            i += static_cast<std::ptrdiff_t>(arr.shape()[0]);
        }
        if (i < 0 || static_cast<std::size_t>(i) >= arr.shape()[0]) {
            return Unexpected{ErrorCode::OutOfRange};
        }
        return arr.data()[i * arr.stride()[0]];
    } else {
        constexpr std::size_t NewRank = Rank - 1;
        if (i < 0) {
            i += static_cast<std::ptrdiff_t>(arr.shape()[Dim]);
        }
        if (i < 0 || static_cast<std::size_t>(i) >= arr.shape()[Dim]) {
            return Unexpected{ErrorCode::OutOfRange};
        }
        Shape<NewRank> shape{};
        Stride<NewRank> stride{};
        std::size_t w = 0;
        for (std::size_t d = 0; d < Rank; ++d) {
            if (d == Dim) {
                continue;
            }
            shape[w] = arr.shape()[d];
            stride[w] = arr.stride()[d];
            ++w;
        }
        const std::ptrdiff_t offset = arr.offset() + arr.stride()[Dim] * i;
        return DataArray<T, NewRank>::share(arr.buffer(), shape, stride, offset);
    }
}

/// 取第 0 维的一行（Rank>=2），返回降秩视图。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> row(const DataArray<T, Rank>& arr, std::ptrdiff_t i) noexcept {
    return drop_axis<0>(arr, i);
}

/// 取最后一维的一列（Rank>=2），返回降秩视图。
template <class T, std::size_t Rank>
    requires(Rank >= 2)
[[nodiscard]] Result<DataArray<T, Rank - 1>> column(const DataArray<T, Rank>& arr, std::ptrdiff_t j) noexcept {
    return drop_axis<Rank - 1>(arr, j);
}

/// 一维取标量（带负索引归一）。
template <class T>
[[nodiscard]] Result<T> index(const DataArray<T, 1>& arr, std::ptrdiff_t i) noexcept {
    if (i < 0) {
        i += static_cast<std::ptrdiff_t>(arr.shape()[0]);
    }
    if (i < 0 || static_cast<std::size_t>(i) >= arr.shape()[0]) {
        return Unexpected{ErrorCode::OutOfRange};
    }
    return arr.data()[i * arr.stride()[0]];
}

/// 二维取标量。
template <class T>
[[nodiscard]] Result<T> index(const DataArray<T, 2>& arr, std::ptrdiff_t i, std::ptrdiff_t j) noexcept {
    const auto r = row(arr, i);
    if (!r) {
        return Unexpected{r.error()};
    }
    return index(r.value(), j);
}

}  // namespace termchart::data
