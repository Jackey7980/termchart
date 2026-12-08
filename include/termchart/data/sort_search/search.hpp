#pragma once
// data/sort_search/search.hpp —— 查找（线性 / 有序区间）。
//
// 规范来源：data_layer_conventions v5.0
//   §29.4  搜索返回"逻辑下标"（行主序），不是字节偏移
//   §29.5  search_sorted 要求输入已升序，否则结果无意义（调用方责任，不逐元素校验）

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"
#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {

/// 线性查找第一个等于 value 的逻辑下标；未找到 → OutOfRange。
template <class T, std::size_t Rank>
[[nodiscard]] Result<std::size_t> find_first(const DataArray<T, Rank>& a, T value) {
    const T* src = a.data();
    std::size_t found = a.size();
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t flat, std::ptrdiff_t off) {
        if (found == a.size() && src[off] == value) {
            found = flat;
        }
    });
    if (found == a.size()) {
        return Unexpected{ErrorCode::OutOfRange};
    }
    return found;
}

/// 有序数组二分查找：返回第一个 >= value 的下标（即 lower_bound），未找到返回 size()。
template <class T, std::size_t Rank>
[[nodiscard]] Result<std::size_t> search_sorted(const DataArray<T, Rank>& a, T value) {
    if (!a.contiguous()) {
        const DataArray<T, 1> flat = flatten(a);
        return search_sorted(flat, value);
    }
    const T* src = a.data();
    std::size_t lo = 0;
    std::size_t hi = a.size();
    // 逻辑序与行主序一致，因此可直接按扁平下标二分
    auto at = [&](std::size_t i) { return src[i]; };
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        const T m = at(mid);
        if (m < value) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

/// 有序数组：返回精确命中的下标；未命中 → OutOfRange。
template <class T, std::size_t Rank>
[[nodiscard]] Result<std::size_t> index_of_sorted(const DataArray<T, Rank>& a, T value) {
    const auto lb = search_sorted(a, value);
    if (!lb) {
        return Unexpected{lb.error()};
    }
    const std::size_t i = lb.value();
    if (i >= a.size() || !(a.data()[i] == value)) {
        return Unexpected{ErrorCode::OutOfRange};
    }
    return i;
}

/// 统计满足 predicate 的元素个数。
template <class T, std::size_t Rank, class Pred>
[[nodiscard]] std::size_t count_if(const DataArray<T, Rank>& a, Pred&& pred) {
    const T* src = a.data();
    std::size_t n = 0;
    detail::for_each_cursor1(a.shape(), a.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (pred(src[off])) {
            ++n;
        }
    });
    return n;
}

/// 非零元素个数。
template <class T, std::size_t Rank>
[[nodiscard]] std::size_t count_nonzero(const DataArray<T, Rank>& a) {
    return count_if(a, [](const T& v) { return v != T{0}; });
}

}  // namespace termchart::data
