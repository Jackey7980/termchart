#pragma once
// data/creation/create.hpp —— 创建入口聚合。
//
// 规范来源：data_layer_conventions v5.0 §14（三种归属）、§24.3（无异常）。
// 使用提示：只需要一个聚合点时 include 本头，不必逐个子头 include。

#include <cstddef>
#include <initializer_list>
#include <span>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/creation/constants.hpp"
#include "termchart/data/creation/from_buffer.hpp"
#include "termchart/data/creation/meshgrid.hpp"
#include "termchart/data/creation/sequences.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// 从初始化列表建一维数组（示例与小数据夹具最常用）。
template <class T>
[[nodiscard]] DataArray<T, 1> from_list(std::initializer_list<T> values) {
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{values.size()});
    if (out.size() != 0) {
        T* p = out.mutable_data();
        std::size_t i = 0;
        for (const T& v : values) {
            p[i++] = v;
        }
    }
    return out;
}

/// 元素类型由列表推导：from_list({1.0, 2.0}) 得到 f64 数组。
template <class T>
[[nodiscard]] DataArray<T, 1> make_1d(std::initializer_list<T> values) {
    return from_list<T>(values);
}

/// 按行主序的扁平数据 + 形状建多维数组（数据被复制进 own 缓冲）。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, Rank>> from_flat(std::span<const T> flat, Shape<Rank> shape) {
    if (flat.size() != shape.size()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    DataArray<T, Rank> out = DataArray<T, Rank>::create(shape);
    if (out.size() != 0) {
        T* p = out.mutable_data();
        for (std::size_t i = 0; i < out.size(); ++i) {
            p[i] = flat[i];
        }
    }
    return out;
}

}  // namespace termchart::data
