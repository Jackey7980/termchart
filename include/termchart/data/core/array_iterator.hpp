#pragma once
// data/core/array_iterator.hpp —— 适配任意步长的多维只读迭代器。
//
// 规范来源：data_layer_conventions v5.0 §30（连续性取舍：连续时走指针，非连续才走游标）、
// §22.3（形状/步长运行期可变，秩编译期固定）。
// 语义：行主序遍历；值语义（拷贝出去即元素副本），不提供写回。

#include <cstddef>
#include <iterator>

#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/shape_stride.hpp"

namespace termchart::data {

template <class T, std::size_t Rank>
class ArrayIterator {
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = const T*;
    using reference = const T&;

    ArrayIterator() noexcept = default;

    ArrayIterator(const DataArray<T, Rank>& arr, bool at_end) noexcept : arr_(&arr) {
        if (!at_end && arr.size() != 0) {
            off_ = 0;
        } else if (at_end) {
            flat_ = arr.size();
        }
    }

    [[nodiscard]] reference operator*() const noexcept { return arr_->data()[off_]; }
    [[nodiscard]] pointer operator->() const noexcept { return &arr_->data()[off_]; }

    ArrayIterator& operator++() noexcept {
        ++flat_;
        if (flat_ >= arr_->size()) {
            return *this;
        }
        advance_cursor();
        return *this;
    }

    ArrayIterator operator++(int) noexcept {
        ArrayIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    [[nodiscard]] bool operator==(const ArrayIterator& other) const noexcept {
        return arr_ == other.arr_ && flat_ == other.flat_;
    }
    [[nodiscard]] bool operator!=(const ArrayIterator& other) const noexcept { return !(*this == other); }

private:
    void advance_cursor() noexcept {
        const Shape<Rank>& shape = arr_->shape();
        const Stride<Rank>& stride = arr_->stride();
        for (std::size_t d = Rank; d-- > 0;) {
            ++idx_[d];
            off_ += stride[d];
            if (idx_[d] < shape[d]) {
                return;
            }
            off_ -= static_cast<std::ptrdiff_t>(idx_[d]) * stride[d];
            idx_[d] = 0;
        }
    }

    const DataArray<T, Rank>* arr_ = nullptr;
    std::size_t flat_ = 0;
    std::ptrdiff_t off_ = 0;
    std::size_t idx_[kMaxRank]{};
};

/// 构造范围 for 用的迭代器对（不污染 DataArray 的成员接口）。
template <class T, std::size_t Rank>
[[nodiscard]] ArrayIterator<T, Rank> begin(const DataArray<T, Rank>& arr) noexcept {
    return ArrayIterator<T, Rank>{arr, false};
}

template <class T, std::size_t Rank>
[[nodiscard]] ArrayIterator<T, Rank> end(const DataArray<T, Rank>& arr) noexcept {
    return ArrayIterator<T, Rank>{arr, true};
}

}  // namespace termchart::data
