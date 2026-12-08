#pragma once
// data/creation/meshgrid.hpp —— 网格坐标。
//
// 规范来源：data_layer_conventions v5.0 §30（一次算完步长，循环里不重算形状）。
// 热力图 / 3D 曲面：把一维坐标轴扩成二维网格，两个结果都是 ny×nx 的 own 数组。

#include <cstddef>
#include <utility>

#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"

namespace termchart::data {

/// np.meshgrid 的默认（'xy'）语义：
///   X[i][j] = x[j]（沿列复制），Y[i][j] = y[i]（沿行复制）。
/// 两个结果的形状都是 {ny, nx}，独立缓冲，可各自改写。
template <class T>
[[nodiscard]] std::pair<DataArray<T, 2>, DataArray<T, 2>> meshgrid(const DataArray<T, 1>& x,
                                                                  const DataArray<T, 1>& y) {
    const std::size_t nx = x.shape()[0];
    const std::size_t ny = y.shape()[0];
    DataArray<T, 2> gx = DataArray<T, 2>::create(Shape<2>{ny, nx});
    DataArray<T, 2> gy = DataArray<T, 2>::create(Shape<2>{ny, nx});
    if (nx == 0 || ny == 0) {
        return {gx, gy};
    }

    T* px = gx.mutable_data();
    T* py = gy.mutable_data();
    const T* sx = x.data();
    const T* sy = y.data();
    for (std::size_t i = 0; i < ny; ++i) {
        const T yv = sy[i * static_cast<std::size_t>(y.stride()[0])];
        const std::size_t row = i * nx;
        for (std::size_t j = 0; j < nx; ++j) {
            px[row + j] = sx[j * static_cast<std::size_t>(x.stride()[0])];
            py[row + j] = yv;
        }
    }
    return {gx, gy};
}

/// 单轴网格：把一维坐标摊成 ny×nx 的 X 网格（无 Y）。
template <class T>
[[nodiscard]] DataArray<T, 2> meshgrid_x(const DataArray<T, 1>& x, std::size_t ny) {
    const std::size_t nx = x.shape()[0];
    DataArray<T, 2> gx = DataArray<T, 2>::create(Shape<2>{ny, nx});
    if (nx == 0 || ny == 0) {
        return gx;
    }
    T* px = gx.mutable_data();
    const T* sx = x.data();
    const std::ptrdiff_t step = x.stride()[0];
    for (std::size_t i = 0; i < ny; ++i) {
        const std::size_t row = i * nx;
        for (std::size_t j = 0; j < nx; ++j) {
            px[row + j] = sx[static_cast<std::ptrdiff_t>(j) * step];
        }
    }
    return gx;
}

}  // namespace termchart::data
