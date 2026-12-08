#pragma once
// data/core/data_array.hpp —— 一维同名、多维带 Rank 的 ndarray。
//
// 规范来源：data_layer_conventions v5.0
//   §22.1  DataArray<T>：形状 + 步长 + 起始偏移 + 一个 buffer 的 shared_ptr
//   §22.4  容器只持有共享句柄；拷贝即共享（写法用 COW）
//   §22.5  广播结果只读，要写必须先 clone
//   §23.1  reshape 只改 shape/stride，不搬数据
//   §24.3  按索引取值返回 Result（无异常）
//   §26.3  COW：use_count()>1 的写必须复制
//   §27.5  名字叫 DataArray，不叫 Tensor/Matrix/ndarray
//
// 与 L04 结构文档的差异：文档要求「运行时 dtype 枚举 + std::vector<size_t> shape」，
// 与 conventions §8「禁止复刻 NumPy dtype 系统」、§22.3「Shape<Rank> 编译期维度」冲突，
// 此处以 conventions 为准（见 data/core/dtype.hpp 顶部说明）。

#include <cstddef>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/core/shape_stride.hpp"
#include "termchart/data/core/storage.hpp"
#include "termchart/util/assert.hpp"

namespace termchart::data {

/// 共享缓冲 + 形状/步长/偏移的只读语义容器。T 必须是可平凡复制元素
/// （标量或 math::Unit<N,S>），禁止 std::string / std::vector 之类堆元素（§26.1）。
template <class T, std::size_t Rank = 1>
class DataArray {
    static_assert(std::is_trivially_copyable_v<T>,
                  "DataArray 元素必须可平凡复制（标量或 Unit<N,S>）；"
                  "字符串/嵌套容器请用 Series 或 DataFrame");
    static_assert(Rank >= 1, "Rank 至少为 1；标量语义由调用方处理（§24.5）");

public:
    using element_type = T;
    using value_type = T;
    static constexpr std::size_t rank = Rank;

    // ---------------------------------------------------------------------
    // 构造
    // ---------------------------------------------------------------------
    DataArray() noexcept = default;

    /// own：库分配新内存（未初始化）。
    [[nodiscard]] static DataArray create(Shape<Rank> shape) {
        DataArray out;
        out.shape_ = shape;
        out.stride_ = row_major_stride(shape);
        out.buf_ = Buffer::allocate(shape.size() * sizeof(T));
        return out;
    }

    /// borrow：调用方内存，生命周期由调用方保证，库不释放（§14.1）。
    [[nodiscard]] static DataArray borrow(T* data, Shape<Rank> shape, Stride<Rank> stride) noexcept {
        DataArray out;
        out.shape_ = shape;
        out.stride_ = stride;
        out.borrowed_ = data;
        out.read_only_ = is_broadcast_view(stride);
        return out;
    }

    /// borrow（只读）：const 指针，永不可写。
    [[nodiscard]] static DataArray borrow(const T* data, Shape<Rank> shape, Stride<Rank> stride) noexcept {
        DataArray out = borrow(const_cast<T*>(data), shape, stride);
        out.read_only_ = true;
        return out;
    }

    /// share：共享既有 buffer（含偏移），引用同一块内存（§14.2）。
    [[nodiscard]] static DataArray share(std::shared_ptr<Buffer> buf, Shape<Rank> shape, Stride<Rank> stride,
                                         std::ptrdiff_t offset = 0) noexcept {
        DataArray out;
        out.buf_ = std::move(buf);
        out.shape_ = shape;
        out.stride_ = stride;
        out.offset_ = offset;
        out.read_only_ = is_broadcast_view(stride);
        return out;
    }

    // ---------------------------------------------------------------------
    // 元信息
    // ---------------------------------------------------------------------
    [[nodiscard]] std::size_t size() const noexcept { return shape_.size(); }
    [[nodiscard]] std::size_t rank_size() const noexcept { return Rank; }
    [[nodiscard]] bool empty() const noexcept { return size() == 0; }
    [[nodiscard]] const Shape<Rank>& shape() const noexcept { return shape_; }
    [[nodiscard]] const Stride<Rank>& stride() const noexcept { return stride_; }
    [[nodiscard]] std::ptrdiff_t offset() const noexcept { return offset_; }
    [[nodiscard]] bool read_only() const noexcept { return read_only_; }
    [[nodiscard]] bool contiguous() const noexcept { return is_contiguous(shape_, stride_); }

    /// 是否与其他数组共享同一块 buffer（COW 判定用）。
    [[nodiscard]] bool shared() const noexcept { return buf_ && buf_.use_count() > 1; }

    [[nodiscard]] std::shared_ptr<Buffer> buffer() const noexcept { return buf_; }

    // ---------------------------------------------------------------------
    // 读访问
    // ---------------------------------------------------------------------
    [[nodiscard]] const T* data() const noexcept { return base() + offset_; }

    /// 连续视图；非连续（转置、切片步长>1）时返回 OutOfRange（§24.3 无异常）。
    [[nodiscard]] Result<std::span<const T>> as_span() const noexcept {
        if (!contiguous()) {
            return Unexpected{ErrorCode::Unsupported};
        }
        return std::span<const T>{data(), size()};
    }

    /// L04 文档别名（保持两套文档一致）。
    [[nodiscard]] Result<std::span<const T>> to_span() const noexcept { return as_span(); }

    /// 多维取值（值拷贝，支持 Unit 元素）。越界返回 OutOfRange。
    template <class... Idx>
        requires(sizeof...(Idx) == Rank)
    [[nodiscard]] Result<T> at(Idx... idx) const noexcept {
        const std::size_t idxs[Rank] = {static_cast<std::size_t>(idx)...};
        for (std::size_t i = 0; i < Rank; ++i) {
            if (idxs[i] >= shape_[i]) {
                return Unexpected{ErrorCode::OutOfRange};
            }
        }
        return data()[offset_of(shape_, stride_, idxs)];
    }

    /// 一维下标（仅 Rank==1），不做边界检查（热路径）。
    [[nodiscard]] const T& operator[](std::size_t i) const noexcept {
        TERMCHART_ASSERT(i < shape_[0]);
        return data()[i * stride_[0]];
    }

    // ---------------------------------------------------------------------
    // 写访问（COW + 广播物化）
    // ---------------------------------------------------------------------
    /// 连续首指针。非连续或广播视图会先物化成独立连续副本（写时整理）。
    [[nodiscard]] T* mutable_data() {
        detach_for_write(/*need_contiguous=*/true);
        return base() + offset_;
    }

    /// 单元素写（不强制物化连续，仅处理广播/共享）。
    template <class... Idx>
        requires(sizeof...(Idx) == Rank)
    Status set(Idx... idx, T value) {
        const std::size_t idxs[Rank] = {static_cast<std::size_t>(idx)...};
        for (std::size_t i = 0; i < Rank; ++i) {
            if (idxs[i] >= shape_[i]) {
                return ErrorCode::OutOfRange;
            }
        }
        detach_for_write(/*need_contiguous=*/false);
        const std::ptrdiff_t off = offset_of(shape_, stride_, idxs);
        base()[offset_ + off] = value;
        return ErrorCode::Ok;
    }

    /// 一维可写引用（仅 Rank==1）。
    [[nodiscard]] T& operator[](std::size_t i) {
        TERMCHART_ASSERT(i < shape_[0]);
        detach_for_write(/*need_contiguous=*/false);
        return base()[offset_ + i * stride_[0]];
    }

    // ---------------------------------------------------------------------
    // 视图
    // ---------------------------------------------------------------------

    /// 深拷贝（独立 buffer）。
    [[nodiscard]] DataArray clone() const {
        DataArray out;
        out.shape_ = shape_;
        out.stride_ = row_major_stride(shape_);
        out.buf_ = Buffer::allocate(size() * sizeof(T));
        if (size() != 0) {
            T* dst = static_cast<T*>(out.buf_->data());
            copy_strided_to(dst, data());
        }
        return out;
    }

    /// 浅共享视图：拷贝句柄，同一块内存（§14.2）。
    [[nodiscard]] DataArray share_view() const noexcept { return *this; }

    /// 一维切片视图（Rank==1）。
    [[nodiscard]] DataArray slice(std::size_t start, std::size_t count) const noexcept {
        static_assert(Rank == 1, "slice 目前只提供一维；多维请用多维变参视图");
        DataArray out = *this;
        out.shape_[0] = count;
        out.offset_ = offset_ + static_cast<std::ptrdiff_t>(start) * stride_[0];
        return out;
    }

    /// 一维翻转视图（负步长，写时会物化）。
    [[nodiscard]] DataArray flip() const noexcept {
        static_assert(Rank == 1, "flip 目前只提供一维");
        DataArray out = *this;
        out.stride_[0] = -stride_[0];
        out.offset_ = offset_ + static_cast<std::ptrdiff_t>(shape_[0] - 1) * stride_[0];
        return out;
    }

    /// reshape：元素总数不变时只改 shape/stride，不搬数据（§23.1）。
    /// 元素总数不等或视图非连续时失败。
    template <std::size_t NewRank>
    [[nodiscard]] Result<DataArray<T, NewRank>> reshape(Shape<NewRank> shape) const noexcept {
        if (shape.size() != size()) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
        if (!contiguous()) {
            return Unexpected{ErrorCode::Unsupported};
        }
        return DataArray<T, NewRank>::share(buf_, shape, row_major_stride(shape), offset_);
    }

    /// 广播到更大形状：返回步长为 0 的只读视图（§22.5，写时物化）。
    template <std::size_t NewRank>
    [[nodiscard]] Result<DataArray<T, NewRank>> broadcast_to(Shape<NewRank> shape) const noexcept
        requires(NewRank >= Rank) {
        if constexpr (NewRank != Rank) {
            return Unexpected{ErrorCode::Unsupported};  // 升维广播需显式 expand_dims
        } else {
            const auto merged = broadcast_shape(shape_, shape);
            if (!merged || merged.value() != shape) {
                return Unexpected{ErrorCode::InvalidArgument};
            }
            DataArray out = DataArray::share(buf_, shape, broadcast_stride(shape_, stride_, shape), offset_);
            out.read_only_ = true;
            return out;
        }
    }

private:
    [[nodiscard]] T* base() const noexcept {
        if (borrowed_ != nullptr) {
            return borrowed_;
        }
        return buf_ ? static_cast<T*>(buf_->data()) : nullptr;
    }

    /// 非连续 / 广播 / 只读 → 按行主序物化成独立连续副本。
    void materialize() {
        const std::size_t n = size();
        auto fresh = Buffer::allocate(n * sizeof(T));
        T* dst = static_cast<T*>(fresh->data());
        if (n != 0) {
            copy_strided_to(dst, base() + offset_);
        }
        buf_ = std::move(fresh);
        borrowed_ = nullptr;
        offset_ = 0;
        stride_ = row_major_stride(shape_);
        read_only_ = false;
    }

    /// 多维步长拷贝：按 odometer 遍历。
    void copy_strided_to(T* dst, const T* src) const {
        const std::size_t n = size();
        std::size_t idx[kMaxRank]{};
        std::ptrdiff_t off = 0;
        for (std::size_t flat = 0; flat < n; ++flat) {
            dst[flat] = src[off];
            for (std::size_t d = Rank; d-- > 0;) {
                ++idx[d];
                off += stride_[d];
                if (idx[d] < shape_[d]) {
                    break;
                }
                off -= static_cast<std::ptrdiff_t>(idx[d]) * stride_[d];
                idx[d] = 0;
            }
        }
    }

    /// 写前处理：只读/广播视图物化；共享 buffer 复制。
    void detach_for_write(bool need_contiguous) {
        if (read_only_ || (need_contiguous && !contiguous())) {
            materialize();
            return;
        }
        if (buf_ && buf_.use_count() > 1) {
            buf_ = buf_->clone();
        }
    }

    std::shared_ptr<Buffer> buf_{};
    T* borrowed_ = nullptr;
    Shape<Rank> shape_{};
    Stride<Rank> stride_{};
    std::ptrdiff_t offset_ = 0;
    bool read_only_ = false;
};

}  // namespace termchart::data
