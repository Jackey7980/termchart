#pragma once
// data/series/fill_missing.hpp —— 缺失值处理（NaN 视为缺失）。
//
// NaN 判定：std::isnan(value) —— IEEE 754 静默 NaN / 信号 NaN 都算缺失。
// 三种策略：
//   ForwardFill   ：沿用前一个非缺失值（适合时间序列）
//   LinearInterp  ：相邻非缺失值线性插值（端点外用前/后端值延拓）
//   Drop          ：只保留非缺失值
//
// 数据面：与 L04 数值内核统一——`DataArray<f64,1>` 与 `std::vector<double>` 两个入口
// 共用同一份算法（vector 版本经只读/可变视图转发到数组版本），不再各写一套。

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/data/core/data_array.hpp"
#include "termchart/export.hpp"

namespace termchart::data {

enum class FillStrategy : std::uint8_t {
    ForwardFill,
    LinearInterp,
    Drop,
};

[[nodiscard]] TERMCHART_API const char* fill_strategy_name(FillStrategy s) noexcept;

// ── 序列（vector）入口：就地改写 ──────────────────────────────────────────
// 全 NaN 全部保持 NaN（ForwardFill/LinearInterp 都这样）。返回被填充的个数。
[[nodiscard]] TERMCHART_API std::size_t fill_missing(std::vector<double>& values, FillStrategy strategy) noexcept;

// Drop：返回新 vector（仅非缺失值）。
[[nodiscard]] TERMCHART_API std::vector<double> drop_missing(const std::vector<double>& values);

// 计数：返回 NaN 个数。
[[nodiscard]] TERMCHART_API std::size_t count_missing(const std::vector<double>& values) noexcept;

// ── 数组（DataArray）入口：同一份算法，就地改写；只读视图返回 0 ──────────
[[nodiscard]] TERMCHART_API std::size_t fill_missing(DataArray<f64, 1>& values, FillStrategy strategy) noexcept;

[[nodiscard]] TERMCHART_API DataArray<f64, 1> drop_missing(const DataArray<f64, 1>& values);

[[nodiscard]] TERMCHART_API std::size_t count_missing(const DataArray<f64, 1>& values) noexcept;

}  // namespace termchart::data
