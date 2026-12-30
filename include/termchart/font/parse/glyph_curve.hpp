// glyph_curve.hpp —— 保留曲线的字形轮廓（字体单位、y 向上）
//
// 与 GlyphOutline（已按 pixel_size 缩放并展平为折线）不同，GlyphCurve 保留
// 二次/三次贝塞尔曲线段，供字体转换（TTF↔OTF）、子集重建与 UFO 导出使用。
// 坐标约定：字体单位、y 向上、每个轮廓以 Move 开头、Close 结尾。
#ifndef TERMCHART_FONT_PARSE_GLYPH_CURVE_HPP
#define TERMCHART_FONT_PARSE_GLYPH_CURVE_HPP

#include <cstdint>
#include <vector>

namespace termchart::font::parse {

/// 轮廓段类型。
enum class CurveSegmentKind : std::uint8_t {
    Move,       ///< 轮廓起点。
    Line,       ///< 直线到当前段终点 `(x, y)`。
    Quadratic,  ///< 二次贝塞尔：控制点 `(x1, y1)`，终点 `(x, y)`。
    Cubic,      ///< 三次贝塞尔：控制点 `(x1, y1)`、`(x2, y2)`，终点 `(x, y)`。
    Close,      ///< 闭合当前轮廓。
};

/// 一段轮廓指令；仅使用对应 kind 有效的坐标字段。
struct CurveSegment {
    CurveSegmentKind kind = CurveSegmentKind::Move;  ///< 段类型。
    double x1 = 0.0;  ///< Quadratic/Cubic 控制点 1 的 x。
    double y1 = 0.0;  ///< Quadratic/Cubic 控制点 1 的 y。
    double x2 = 0.0;  ///< Cubic 控制点 2 的 x。
    double y2 = 0.0;  ///< Cubic 控制点 2 的 y。
    double x = 0.0;   ///< Move/Line/Quadratic/Cubic 终点 x。
    double y = 0.0;   ///< Move/Line/Quadratic/Cubic 终点 y。
};

/// 单个闭合轮廓（字体单位、y 向上）。
struct CurveContour {
    std::vector<CurveSegment> segments;  ///< 从 Move 开始、Close 结束的段序列。
};

/// 字形曲线轮廓集合。
struct GlyphCurve {
    std::vector<CurveContour> contours;  ///< 全部轮廓；空字形为空。
};

/// 判断一段是否为曲线（Quadratic 或 Cubic）。
[[nodiscard]] inline bool is_curve_segment(const CurveSegment& seg) noexcept {
    return seg.kind == CurveSegmentKind::Quadratic || seg.kind == CurveSegmentKind::Cubic;
}

}  // namespace termchart::font::parse

#endif  // TERMCHART_FONT_PARSE_GLYPH_CURVE_HPP
