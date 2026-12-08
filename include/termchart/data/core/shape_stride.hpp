#pragma once
// data/core/shape_stride.hpp —— 运行时形状与步长。
//
// 规范来源：data_layer_conventions v5.0 §22.3（Shape<Rank> 只有 ext[Rank]）、
// §24.5（Rank<0> 拒绝）、§24.8（分量级广播不得混入形状广播）、
// §35.3 / §35.4（广播规格与 0 维退化）、§34（位置口径不自转）。
//
// 形状与步长是两个结构不是同一个：
//   Shape<Rank>  —— 各维元素个数（std::size_t，无负值）
//   Stride<Rank> —— 各维跳步（std::ptrdiff_t，**元素为单位**，允许负值）
// 标量数据层不发明字节步长：字节数由元素类型在访问时相乘得到，
// 这样同一份 stride 可以跨元素宽度共享（§22.2 共享缓冲区）。

#include <cstddef>
#include <utility>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"

namespace termchart::data {

inline constexpr std::size_t kMaxRank = 8;

/// 运行时形状。Rank 在编译期固定，元素个数在各维运行期可变。
template <std::size_t Rank>
struct Shape {
    static_assert(Rank >= 1, "Rank 至少为 1；标量语义请由调用方自行处理（§24.5）");
    static_assert(Rank <= kMaxRank, "超出 8 维建议改用显式嵌套结构");

    std::size_t ext[Rank]{};

    [[nodiscard]] constexpr std::size_t& operator[](std::size_t i) noexcept { return ext[i]; }
    [[nodiscard]] constexpr const std::size_t& operator[](std::size_t i) const noexcept { return ext[i]; }

    /// 总元素个数（含 0 维退化：任一维为 0 则为 0）。
    [[nodiscard]] constexpr std::size_t size() const noexcept {
        std::size_t total = 1;
        for (std::size_t i = 0; i < Rank; ++i) {
            if (ext[i] == 0) {
                return 0;
            }
            total *= ext[i];
        }
        return total;
    }

    [[nodiscard]] constexpr bool empty() const noexcept { return size() == 0; }

    [[nodiscard]] constexpr bool operator==(const Shape& other) const noexcept {
        for (std::size_t i = 0; i < Rank; ++i) {
            if (ext[i] != other.ext[i]) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] constexpr bool operator!=(const Shape& other) const noexcept { return !(*this == other); }
};

/// 运行时步长（元素为单位）。负值合法（翻转视图），0 合法（广播视图）。
template <std::size_t Rank>
struct Stride {
    static_assert(Rank >= 1, "Rank 至少为 1");
    static_assert(Rank <= kMaxRank, "超出 8 维建议改用显式嵌套结构");

    std::ptrdiff_t s[Rank]{};

    [[nodiscard]] constexpr std::ptrdiff_t& operator[](std::size_t i) noexcept { return s[i]; }
    [[nodiscard]] constexpr const std::ptrdiff_t& operator[](std::size_t i) const noexcept { return s[i]; }

    [[nodiscard]] constexpr bool operator==(const Stride& other) const noexcept {
        for (std::size_t i = 0; i < Rank; ++i) {
            if (s[i] != other.s[i]) {
                return false;
            }
        }
        return true;
    }
};

/// C 顺序（行主序）步长：最后一维步长 1，向前累乘。
template <std::size_t Rank>
[[nodiscard]] constexpr Stride<Rank> row_major_stride(const Shape<Rank>& shape) noexcept {
    Stride<Rank> out{};
    std::ptrdiff_t acc = 1;
    for (std::size_t i = Rank; i-- > 0;) {
        out[i] = acc;
        acc *= static_cast<std::ptrdiff_t>(shape[i] == 0 ? 1 : shape[i]);
    }
    return out;
}

/// 连续判定：形状非空时，按行主序的步长必须逐维等于 row_major_stride。
/// 空形状视为连续（无元素需要跳步）。
template <std::size_t Rank>
[[nodiscard]] constexpr bool is_contiguous(const Shape<Rank>& shape,
                                           const Stride<Rank>& stride) noexcept {
    if (shape.empty()) {
        return true;
    }
    const Stride<Rank> canonical = row_major_stride(shape);
    for (std::size_t i = 0; i < Rank; ++i) {
        if (stride[i] != canonical[i]) {
            return false;
        }
    }
    return true;
}

/// 多维下标 → 线性偏移（元素单位）。
template <std::size_t Rank>
[[nodiscard]] constexpr std::ptrdiff_t offset_of(const Shape<Rank>&, const Stride<Rank>& stride,
                                                const std::size_t* indices) noexcept {
    std::ptrdiff_t off = 0;
    for (std::size_t i = 0; i < Rank; ++i) {
        off += stride[i] * static_cast<std::ptrdiff_t>(indices[i]);
    }
    return off;
}

/// 广播形状（§35.3）：逐维相等取原值，一方为 1 取另一方，否则失败。
template <std::size_t Rank>
[[nodiscard]] constexpr Result<Shape<Rank>> broadcast_shape(const Shape<Rank>& a, const Shape<Rank>& b) noexcept {
    Shape<Rank> out{};
    for (std::size_t i = 0; i < Rank; ++i) {
        if (a[i] == b[i]) {
            out[i] = a[i];
        } else if (a[i] == 1) {
            out[i] = b[i];
        } else if (b[i] == 1) {
            out[i] = a[i];
        } else {
            return Unexpected{ErrorCode::InvalidArgument};  // 该维既不等又都不是 1
        }
    }
    return out;
}

/// 把 src 的步长映射到 dst 形状：被扩宽的维步长置 0（广播视图，写时复制）。
template <std::size_t Rank>
[[nodiscard]] constexpr Stride<Rank> broadcast_stride(const Shape<Rank>& src_shape,
                                                      const Stride<Rank>& src_stride,
                                                      const Shape<Rank>& dst_shape) noexcept {
    Stride<Rank> out{};
    for (std::size_t i = 0; i < Rank; ++i) {
        out[i] = (src_shape[i] == dst_shape[i]) ? src_stride[i] : 0;
    }
    return out;
}

/// 视图是否可写：任一步长为 0 即广播视图，多对一，必须复制后才能写（§22.5）。
template <std::size_t Rank>
[[nodiscard]] constexpr bool is_broadcast_view(const Stride<Rank>& stride) noexcept {
    for (std::size_t i = 0; i < Rank; ++i) {
        if (stride[i] == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace termchart::data
