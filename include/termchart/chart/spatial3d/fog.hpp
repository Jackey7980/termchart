// fog.hpp —— 深度雾：线性/指数衰减；4D 复用本文件，把 w 距离当深度键传入
//
// 明度是审美（本层），与 math 的法向-光照标量（物理）严格分开。
#ifndef TERMCHART_CHART_SPATIAL3D_FOG_HPP
#define TERMCHART_CHART_SPATIAL3D_FOG_HPP

#include <algorithm>
#include <cmath>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/core/rgb.hpp"
#include "termchart/core/style.hpp"

namespace termchart::chart::spatial3d {

enum class FogMode { Linear, Exponential, Exponential2 };

[[nodiscard]] inline double fog_factor(double depth, double start, double end,
                                       FogMode mode) noexcept {
    const double d = util::clamp<double>(depth, 0.0, 1.0);
    switch (mode) {
        case FogMode::Linear: {
            if (!(end > start)) return d;
            return util::clamp<double>((d - start) / (end - start), 0.0, 1.0);
        }
        case FogMode::Exponential:
            return 1.0 - std::exp(-std::max(0.0, d - start) * 2.0);
        case FogMode::Exponential2:
        default:
            return 1.0 - std::exp(-std::pow(std::max(0.0, d - start) * 2.0, 2.0));
    }
}

// 只对真彩颜色做逐通道混合；索引色原样返回（ANSI 调色板无法表达任意插值）。
[[nodiscard]] inline Color apply_fog(Color color, double depth, Color fog_color = Color::rgb(24, 28, 36),
                                     double start = 0.25, double end = 1.0,
                                     FogMode mode = FogMode::Linear) noexcept {
    const double f = fog_factor(depth, start, end, mode);
    if (!(f > 0.0) || color.kind() != ColorKind::Rgb || fog_color.kind() != ColorKind::Rgb) {
        return color;
    }
    const Rgb a = color.rgb();
    const Rgb b = fog_color.rgb();
    const auto mix = [f](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<double>(x) * (1.0 - f) +
                                         static_cast<double>(y) * f);
    };
    return Color::rgb(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b));
}

}  // namespace termchart::chart::spatial3d

#endif
