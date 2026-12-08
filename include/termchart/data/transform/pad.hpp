#pragma once
// data/transform/pad.hpp —— 一维端部填充。
//
// 规范来源：data_layer_conventions v5.0
//   §34.10  填充只沿最外层序列方向（图表留白），返回一维
//   §34.11  Reflect 模式镜像不含端点元素（与 NumPy 的 'reflect' 一致）

#include <cstddef>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"

namespace termchart::data {

enum class PadMode : unsigned char { Constant = 0, Edge, Reflect };

/// 端部填充：前面 before 个、后面 after 个。
template <class T, std::size_t Rank>
[[nodiscard]] Result<DataArray<T, 1>> pad(const DataArray<T, Rank>& a, std::size_t before, std::size_t after,
                                         T value, PadMode mode = PadMode::Constant) {
    const DataArray<T, 1> flat = flatten(a);
    const std::size_t n = flat.size();
    if (n == 0 && mode != PadMode::Constant) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const std::size_t total = before + n + after;
    DataArray<T, 1> out = DataArray<T, 1>::create(Shape<1>{total});
    if (total == 0) {
        return out;
    }
    T* dst = out.mutable_data();
    const T* src = flat.data();

    auto sample = [&](std::ptrdiff_t raw) -> T {
        if (raw >= 0 && static_cast<std::size_t>(raw) < n) {
            return src[raw];
        }
        switch (mode) {
            case PadMode::Constant:
                return value;
            case PadMode::Edge:
                return (raw < 0) ? src[0] : src[n - 1];
            case PadMode::Reflect: {
                // 以周期 2(n-1) 折叠
                if (n == 1) {
                    return src[0];
                }
                const std::ptrdiff_t period = static_cast<std::ptrdiff_t>(2 * (n - 1));
                std::ptrdiff_t p = raw % period;
                if (p < 0) {
                    p += period;
                }
                return (p < static_cast<std::ptrdiff_t>(n)) ? src[p] : src[period - p];
            }
        }
        return value;
    };

    for (std::size_t i = 0; i < total; ++i) {
        dst[i] = sample(static_cast<std::ptrdiff_t>(i) - static_cast<std::ptrdiff_t>(before));
    }
    return out;
}

/// 便捷入口：常数填充。
template <class T, std::size_t Rank>
[[nodiscard]] DataArray<T, 1> pad_constant(const DataArray<T, Rank>& a, std::size_t before, std::size_t after,
                                          T value) {
    const auto r = pad(a, before, after, value, PadMode::Constant);
    return r ? r.value() : flatten(a);
}

}  // namespace termchart::data
