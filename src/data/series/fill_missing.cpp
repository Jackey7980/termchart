#include "termchart/data/series/fill_missing.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/data/utils/data_algo_aux.hpp"

namespace termchart::data {
namespace {

// 唯一一份算法：作用于连续内存 + 长度，就地改写。
std::size_t fill_missing_impl(double* p, std::size_t n, FillStrategy strategy) noexcept {
    if (p == nullptr || n == 0) {
        return 0;
    }
    std::size_t filled = 0;

    if (strategy == FillStrategy::ForwardFill) {
        double last = std::nan("");
        bool any = false;
        for (std::size_t i = 0; i < n; ++i) {
            if (std::isnan(p[i])) {
                if (any) {
                    p[i] = last;
                }
                ++filled;
            } else {
                last = p[i];
                any = true;
            }
        }
        return filled;
    }

    if (strategy == FillStrategy::LinearInterp) {
        // 两遍 O(N)：先收集非 NaN 锚点，再在相邻锚点之间插值；
        // 首/尾空洞用最近锚点延拓。
        std::vector<std::size_t> anchors;
        anchors.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (!std::isnan(p[i])) {
                anchors.push_back(i);
            }
        }
        if (anchors.empty()) {
            return 0;  // 全 NaN：无可填充
        }

        std::size_t a = 0;
        for (std::size_t i = 0; i < n; ++i) {
            if (!std::isnan(p[i])) {
                while (a + 1 < anchors.size() && anchors[a + 1] <= i) {
                    ++a;
                }
                continue;
            }
            ++filled;
            if (i < anchors.front()) {
                p[i] = p[anchors.front()];
                continue;
            }
            if (i > anchors.back()) {
                p[i] = p[anchors.back()];
                continue;
            }
            const std::size_t left = anchors[a];
            const std::size_t right = anchors[a + 1];
            const double t = static_cast<double>(i - left) / static_cast<double>(right - left);
            p[i] = p[left] * (1.0 - t) + p[right] * t;
        }
        return filled;
    }

    return 0;  // Drop 不在就地路径
}

}  // namespace

const char* fill_strategy_name(FillStrategy s) noexcept {
    switch (s) {
    case FillStrategy::ForwardFill:  return "forward_fill";
    case FillStrategy::LinearInterp: return "linear_interp";
    case FillStrategy::Drop:         return "drop";
    }
    return "?";
}

std::size_t fill_missing(std::vector<double>& values, FillStrategy strategy) noexcept {
    if (strategy == FillStrategy::Drop) {
        return 0;  // Drop 用 drop_missing
    }
    return fill_missing_impl(values.data(), values.size(), strategy);
}

std::size_t fill_missing(DataArray<f64, 1>& values, FillStrategy strategy) noexcept {
    const std::size_t n = values.size();
    if (n == 0 || values.read_only() || strategy == FillStrategy::Drop) {
        return 0;
    }
    if (values.contiguous()) {
        return fill_missing_impl(values.mutable_data(), n, strategy);
    }
    // 非连续视图（切片/负步长）：取到连续缓冲、填充、再按原步长写回。
    // 注意不能走 mutable_data()：它对非连续数组会 detach 出私有副本（写不回借用内存），
    // 这里直接写借用内存（入口已排除 read_only，生命周期由调用方保证）。
    std::vector<double> tmp(n);
    detail::for_each_cursor1(values.shape(), values.stride(),
                             [&](std::size_t flat, std::ptrdiff_t off) { tmp[flat] = values.data()[off]; });
    const std::size_t filled = fill_missing_impl(tmp.data(), n, strategy);
    f64* dst = const_cast<f64*>(values.data());
    detail::for_each_cursor1(values.shape(), values.stride(),
                             [&](std::size_t flat, std::ptrdiff_t off) { dst[off] = tmp[flat]; });
    return filled;
}

std::vector<double> drop_missing(const std::vector<double>& values) {
    std::vector<double> out;
    out.reserve(values.size());
    for (double v : values) {
        if (!std::isnan(v)) {
            out.push_back(v);
        }
    }
    return out;
}

DataArray<f64, 1> drop_missing(const DataArray<f64, 1>& values) {
    std::vector<double> keep;
    keep.reserve(values.size());
    detail::for_each_cursor1(values.shape(), values.stride(), [&](std::size_t, std::ptrdiff_t off) {
        const double v = values.data()[off];
        if (!std::isnan(v)) {
            keep.push_back(v);
        }
    });
    DataArray<f64, 1> out = DataArray<f64, 1>::create(Shape<1>{keep.size()});
    if (!keep.empty()) {
        std::copy(keep.begin(), keep.end(), out.mutable_data());
    }
    return out;
}

std::size_t count_missing(const std::vector<double>& values) noexcept {
    std::size_t n = 0;
    for (double v : values) {
        if (std::isnan(v)) {
            ++n;
        }
    }
    return n;
}

std::size_t count_missing(const DataArray<f64, 1>& values) noexcept {
    std::size_t n = 0;
    detail::for_each_cursor1(values.shape(), values.stride(), [&](std::size_t, std::ptrdiff_t off) {
        if (std::isnan(values.data()[off])) {
            ++n;
        }
    });
    return n;
}

}  // namespace termchart::data
