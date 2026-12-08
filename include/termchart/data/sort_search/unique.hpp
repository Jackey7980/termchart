#pragma once
// data/sort_search/unique.hpp —— 去重。
//
// 规范来源：data_layer_conventions v5.0
//   §29.6  unique 返回升序（先排序后去重）；unique_stable 保首次出现顺序
//   §29.7  计数用 i64，与 NumPy 的 return_counts 一致

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"
#include "termchart/data/sort_search/sort.hpp"

namespace termchart::data {

/// 升序去重值。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> unique(const DataArray<T, Rank>& a) {
    const DataArray<T, 1> sorted = sort_flat(a);
    std::vector<T> values;
    values.reserve(sorted.size());
    const T* p = sorted.data();
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (values.empty() || !(p[i] == values.back())) {
            values.push_back(p[i]);
        }
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{values.size()});
    if (!values.empty()) {
        T* dst = out.mutable_data();
        for (std::size_t i = 0; i < values.size(); ++i) {
            dst[i] = values[i];
        }
    }
    return out;
}

/// 升序去重值 + 每个值的出现次数。
template <class T, std::size_t Rank>
[[nodiscard]] std::pair<DataArray<T, 1>, DataArray<i64, 1>> unique_counts(const DataArray<T, Rank>& a) {
    const DataArray<T, 1> sorted = sort_flat(a);
    std::vector<T> values;
    std::vector<i64> counts;
    const T* p = sorted.data();
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (values.empty() || !(p[i] == values.back())) {
            values.push_back(p[i]);
            counts.push_back(1);
        } else {
            ++counts.back();
        }
    }
    DataArray<T, 1> v = DataArray<T, 1>::create(Shape<1>{values.size()});
    DataArray<i64, 1> c = DataArray<i64, 1>::create(Shape<1>{counts.size()});
    if (!values.empty()) {
        T* pv = v.mutable_data();
        i64* pc = c.mutable_data();
        for (std::size_t i = 0; i < values.size(); ++i) {
            pv[i] = values[i];
            pc[i] = counts[i];
        }
    }
    return {v, c};
}

/// 保序去重（首次出现顺序），代价是 O(n) 查表。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> unique_stable(const DataArray<T, Rank>& a) {
    const DataArray<T, 1> flat = flatten(a);
    std::vector<T> values;
    values.reserve(flat.size());
    const T* p = flat.data();
    for (std::size_t i = 0; i < flat.size(); ++i) {
        bool seen = false;
        for (const T& v : values) {
            if (v == p[i]) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            values.push_back(p[i]);
        }
    }
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{values.size()});
    if (!values.empty()) {
        T* dst = out.mutable_data();
        for (std::size_t i = 0; i < values.size(); ++i) {
            dst[i] = values[i];
        }
    }
    return out;
}

}  // namespace termchart::data
