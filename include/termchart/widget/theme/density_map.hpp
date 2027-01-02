// @concept C-06 —— 本文件落地：密度映射（按密度档位映射名称）
// density_map.hpp —— 密度映射
//   调用：DensityMap::factor()（查询档位系数）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_DENSITY_MAP_HPP
#define TERMCHART_WIDGET_THEME_DENSITY_MAP_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 密度档位。
enum class DensityLevel : std::uint8_t { Compact, Cozy, Comfortable };

// 密度映射：档位到系数。
class DensityMap {
public:
    // 查询档位系数。
    static double factor(DensityLevel level) noexcept {
        switch (level) {
            case DensityLevel::Compact: return 0.8;
            case DensityLevel::Cozy: return 1.0;
            case DensityLevel::Comfortable: return 1.2;
        }
        return 1.0;
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_DENSITY_MAP_HPP
