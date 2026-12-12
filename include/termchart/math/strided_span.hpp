// math/strided_span.hpp —— 跨层数据边界的唯一形态：指针 + 维长 + 步长（header-only）
//
// 为什么需要它：上层（data(4)）支持 strides 与广播，切片视图（隔列、转置、广播行）
// 没有连续内存可指。硬转 std::span 只能内部拷贝，"零拷贝"变成"静默拷贝"；但"非连续
// 就一律拷贝"同样错——一份 10^7 元素的体数据拷贝就是 80 MB，比它造成的 cache miss 更贵。
//
// 因此本类只描述视图，不做任何决定；由调用方按两个判定分档（结构文档 5.9）：
//   * contiguous()      —— 全连续，可零成本转 std::span；
//   * unit_innermost()  —— 最内层 stride == 1，外层算基址、内层原生指针递增（可向量化）。
//
// 约定：
//   * strides 可为负（翻转视图）或 0（广播）。任何写入语义都必须先拒绝 stride == 0：
//     同一元素被多次引用，写谁是不确定的。
//   * 本类**不**延长底层数组寿命；生命周期由调用方保证（结构文档 8.7）。
//   * 不做边界检查（debug 断言除外），热循环里的下标由调用方保证。
#ifndef TERMCHART_MATH_STRIDED_SPAN_HPP
#define TERMCHART_MATH_STRIDED_SPAN_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <span>
#include <type_traits>
#include <vector>

namespace termchart::math {

// ── materialize 分档阈值（结构文档 5.9 要求给数字，不给感觉） ─────────────────
//
// 拷贝预算：8 MB 与"输入体积的 1.5 倍"取大者。低于预算且算子重（每元素运算数
// 超过 kMaterializeOpsThreshold）时才值得先压平成连续缓冲。
inline constexpr std::size_t kMaterializeBudgetBytes = std::size_t{8} << 20;
inline constexpr double kMaterializeVolumeFactor = 1.5;
inline constexpr double kMaterializeOpsThreshold = 20.0;

// 是否该先 materialize：bytes 在预算内，且每元素运算数超过阈值。
[[nodiscard]] constexpr bool should_materialize(std::size_t bytes,
                                                double ops_per_element) noexcept {
    const double volume = static_cast<double>(bytes) * kMaterializeVolumeFactor;
    const double budget = volume > static_cast<double>(kMaterializeBudgetBytes)
                              ? volume
                              : static_cast<double>(kMaterializeBudgetBytes);
    return static_cast<double>(bytes) < budget && ops_per_element > kMaterializeOpsThreshold;
}

// materialize() 的返回：调用方负责把 bytes 记账进 notes["copied_bytes"]（结构文档 5.9）。
template <class T>
struct Materialized {
    std::vector<T> buffer;
    std::size_t bytes = 0;
};

// 任意秩、任意步长、可为 const 的视图。Rank 必须 >= 1。
template <class T, std::size_t Rank = 2>
class StridedSpan {
    static_assert(Rank >= 1, "StridedSpan 至少一维");

public:
    using element_type = T;
    using value_type = std::remove_cv_t<T>;
    using shape_type = std::array<std::size_t, Rank>;
    using stride_type = std::ptrdiff_t;
    static constexpr std::size_t rank = Rank;

    constexpr StridedSpan() noexcept = default;

    constexpr StridedSpan(T* data, const shape_type& shape, const std::array<stride_type, Rank>& strides) noexcept
        : data_(data), shape_(shape), strides_(strides) {}

    // 连续视图：按行主序自行推导步长。
    [[nodiscard]] static constexpr StridedSpan contiguous_view(T* data, const shape_type& shape) noexcept {
        std::array<stride_type, Rank> strides{};
        stride_type acc = 1;
        for (std::size_t i = Rank; i-- > 0;) {
            strides[i] = acc;
            acc *= static_cast<stride_type>(shape[i]);
        }
        return StridedSpan(data, shape, strides);
    }

    // 由连续 span 构造：尺寸由调用方按 Rank 给定（一维可省略）。
    [[nodiscard]] static constexpr StridedSpan from_span(std::span<T> s) noexcept {
        static_assert(Rank == 1, "只有一维视图可以直接由 span 推导");
        return contiguous_view(s.data(), shape_type{s.size()});
    }

    [[nodiscard]] constexpr T* data() const noexcept { return data_; }
    [[nodiscard]] constexpr const shape_type& shape() const noexcept { return shape_; }
    [[nodiscard]] constexpr const std::array<stride_type, Rank>& strides() const noexcept { return strides_; }
    [[nodiscard]] constexpr std::size_t shape(std::size_t axis) const noexcept { return shape_[axis]; }
    [[nodiscard]] constexpr stride_type stride(std::size_t axis) const noexcept { return strides_[axis]; }

    [[nodiscard]] constexpr std::size_t size() const noexcept {
        std::size_t n = 1;
        for (std::size_t i = 0; i < Rank; ++i) n *= shape_[i];
        return n;
    }
    [[nodiscard]] constexpr std::size_t bytes() const noexcept { return size() * sizeof(value_type); }
    [[nodiscard]] constexpr bool empty() const noexcept { return data_ == nullptr || size() == 0; }

    // 全连续：步长恰为行主序紧凑打包。此时 as_span() 零成本。
    [[nodiscard]] constexpr bool contiguous() const noexcept {
        stride_type acc = 1;
        for (std::size_t i = Rank; i-- > 0;) {
            if (strides_[i] != acc) return false;
            acc *= static_cast<stride_type>(shape_[i]);
        }
        return true;
    }

    // 最内层步长 == 1：热循环可以按原生指针递增（编译器可向量化）。
    [[nodiscard]] constexpr bool unit_innermost() const noexcept { return strides_[Rank - 1] == 1; }

    // 含 stride == 0：同一元素被多次引用。只读算子可跑，写入必须拒绝。
    [[nodiscard]] constexpr bool broadcast() const noexcept {
        for (std::size_t i = 0; i < Rank; ++i) {
            if (strides_[i] == 0) return true;
        }
        return false;
    }

    // 下标 -> 线性偏移（以元素为单位，可为负）。
    template <class... Idx>
        requires(sizeof...(Idx) == Rank)
    [[nodiscard]] constexpr stride_type offset(Idx... idx) const noexcept {
        const std::size_t ii[Rank] = {static_cast<std::size_t>(idx)...};
        stride_type off = 0;
        for (std::size_t i = 0; i < Rank; ++i) {
            assert(ii[i] < shape_[i]);
            off += static_cast<stride_type>(ii[i]) * strides_[i];
        }
        return off;
    }

    template <class... Idx>
        requires(sizeof...(Idx) == Rank)
    [[nodiscard]] constexpr T& at(Idx... idx) const noexcept {
        return data_[offset(idx...)];
    }

    // 按行主序遍历全部元素；fn 收到 T&。广播视图会重复访问同一元素（只读算子才可用）。
    template <class Fn>
    constexpr void for_each(Fn&& fn) const {
        for (std::size_t i = 0; i < size(); ++i) {
            std::size_t rem = i;
            stride_type off = 0;
            for (std::size_t axis = Rank; axis-- > 0;) {
                const std::size_t coord = shape_[axis] == 0 ? 0 : rem % shape_[axis];
                rem = shape_[axis] == 0 ? 0 : rem / shape_[axis];
                off += static_cast<stride_type>(coord) * strides_[axis];
            }
            fn(data_[off]);
        }
    }

    // 只有在 contiguous() 为真时才允许；否则返回空 span（调用方应先判定）。
    [[nodiscard]] constexpr std::span<T> as_span() const noexcept {
        return contiguous() ? std::span<T>(data_, size()) : std::span<T>{};
    }

    // 显式压平：算法硬要求连续（FFT / 卷积 / 重采样 / 等值面）时使用，并按 5.9 记账。
    [[nodiscard]] Materialized<value_type> materialize() const {
        Materialized<value_type> out;
        out.buffer.resize(size());
        std::size_t w = 0;
        for_each([&out, &w](const T& v) { out.buffer[w++] = static_cast<value_type>(v); });
        out.bytes = out.buffer.size() * sizeof(value_type);
        return out;
    }

private:
    T* data_ = nullptr;
    shape_type shape_{};
    std::array<stride_type, Rank> strides_{};
};

// 便捷工厂：从连续 buff 造 rank 视图（尺寸由调用方给，不做长度校验）。
template <class T, std::size_t Rank>
[[nodiscard]] constexpr StridedSpan<T, Rank> make_strided_span(
    T* data, const std::array<std::size_t, Rank>& shape) noexcept {
    return StridedSpan<T, Rank>::contiguous_view(data, shape);
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_STRIDED_SPAN_HPP
