// connector.hpp —— 折线在字符网格上的三种落笔方式
//
// 字符网格的斜线只能靠 `╱` / `╲` 逐格拼，45° 附近还能看，稍有偏差就成了
// 一长串台阶（状态机的 "reset" 边、地铁图的斜向线路都是这样）。这里把"一条
// 折线怎么变成像素"从各个图里抽出来，统一提供三种分辨率：
//
//   Glyph      —— 一个字符一格（`─ │ ╱ ╲`），最省空间，拐角能合成 `┌┐└┘`
//   Braille    —— 2×4 盲文子像素，斜率任意都平滑，线看起来最细最直
//   HalfBlock  —— 1×2 半块（`▀ ▄ █`），纵向分辨率翻倍，笔画比方块更粗
//
// 三种模式下**轴对齐段一律仍用字符**（`─` / `│` 合成拐角），只有真正的斜段
// 才进子像素层——否则一条横线会被画成一排盲文点，反而比原来更难看。
#ifndef TERMCHART_CANVAS_CONNECTOR_HPP
#define TERMCHART_CANVAS_CONNECTOR_HPP

#include <cstdint>
#include <span>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/point.hpp"
#include "termchart/core/style.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/export.hpp"

namespace termchart::canvas {

enum class ConnectorStyle {
    Glyph = 0,   // 逐格字符（默认，历史行为）
    Braille,     // 2×4 盲文子像素
    HalfBlock,   // 1×2 半块
};

// 折线绘制层：先把所有斜段攒进子像素掩码，最后一次 flush 写回画布。
// 逐段 put 会让后画的边覆盖先画的边在同一格里的点，攒起来按位或才是对的。
class TERMCHART_API ConnectorLayer {
public:
    ConnectorLayer(Canvas& canvas, ConnectorStyle style);
    ~ConnectorLayer();

    ConnectorLayer(const ConnectorLayer&) = delete;
    ConnectorLayer& operator=(const ConnectorLayer&) = delete;

    // 一条折线：轴对齐段合成拐角字符，斜段进子像素层（Glyph 模式则逐格画斜线）。
    void polyline(std::span<const Point> points, const Style& style);

    // 单段。调用方已自行分段时用；不做拐角合成。
    void segment(Point a, Point b, const Style& style);

    // 把子像素层写回画布。析构时自动调用（幂等）。
    void flush();

private:
    struct MaskCell {
        std::uint8_t bits = 0;
        Style style{};
    };

    void mark(Point a, Point b, const Style& style);
    void draw_axis_run(std::span<const Point> points, const Style& style);

    Canvas* canvas_ = nullptr;
    ConnectorStyle style_ = ConnectorStyle::Glyph;
    // 一格一个掩码：形状 (rows, cols)，行主序，取 data::DataArray 而不是自建 vector。
    data::DataArray<MaskCell, 2> cells_;
};

}  // namespace termchart::canvas

#endif  // TERMCHART_CANVAS_CONNECTOR_HPP
