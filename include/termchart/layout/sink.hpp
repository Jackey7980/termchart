// sink.hpp —— 布局落笔的抽象出口
//
// 为什么需要这层：轴、网格、标题、图例的**布局决策**（刻度落在第几列、
// 标签怎么对齐、拐角画在哪一格）只应该有一份；但"落笔"的目标有两种：
//   * canvas::Canvas —— 终端字符格；
//   * Scene —— 矢量 IR（svg / pdf / 未来的交互层）。
// 之前每个 draw_xxx 都直接吃 `canvas::Canvas&`，想导 Scene 就只能把布局
// 逻辑抄一遍，两份实现对同一个刻度迟早会算出不一样的列——这正是
// `canvas/scene_renderer.hpp` 开头警告的"两份解释会分叉"。
//
// 接口刻意按**语义**命名而不是按字符：
//   * put()  —— 字符艺术（角、刻度钩），只能以字符形式存在；
//   * text() —— 一段文本，起点是左上格；
//   * line() —— "这里有一条线"，用实线还是虚线由调用方按语义指定，
//               至于最终是 ─ 还是盲文点，交给 sink 的实现决定。
#ifndef TERMCHART_LAYOUT_SINK_HPP
#define TERMCHART_LAYOUT_SINK_HPP

#include <cstdint>
#include <string_view>

#include "termchart/core/point.hpp"
#include "termchart/core/style.hpp"
#include "termchart/export.hpp"

namespace termchart::layout {

// 线的语义类别。Solid 是"数据/边框"这类实线；Dashed 是网格、参考线。
// 分开的理由：终端侧它们是不同字符（─ vs ┄），Scene 侧实线可以走矢量
// 描边、虚线必须保留虚线外观（盲文光栅化会把虚线变成实线）。
enum class LineStyle : std::uint8_t { Solid, Dashed };

// 终端侧的默认线字符。放在公开头里，是因为 CanvasSink 与 SceneSink 都要用
// 同一套字形；两处各写一份 U+2500 迟早会出现一个 ─、一个 ━。
inline constexpr char32_t kSolidH = U'\u2500';   // ─
inline constexpr char32_t kSolidV = U'\u2502';   // │
inline constexpr char32_t kDashedH = U'\u2504';  // ┄
inline constexpr char32_t kDashedV = U'\u2506';  // ┆

// 坐标轴角点与刻度钩同样有左右之分：左轴与 x 轴相交画 └，右轴相交画 ┘。
// 方向必须由所在边决定，不能把 └ 当"通用角"复用（右轴会变成朝右连接）。
inline constexpr char32_t kAxisCornerLeft = U'\u2514';   // └
inline constexpr char32_t kAxisCornerRight = U'\u2518';  // ┘
inline constexpr char32_t kAxisTickDown = U'\u2534';     // ┴
inline constexpr char32_t kAxisTickRight = U'\u2524';    // ┤
inline constexpr char32_t kAxisTickLeft = U'\u251c';     // ├

// 落笔通道：绘制器用它标出"这一段属于网格/轴/图例/标题"，让 sink 能按
// 调用方的开关**整段**丢弃或整段换样式。存在的理由：否则每个图种都要在
// 自己的绘制实现里写 `if (opts.draw_grid)`，71 个图种就有 71 份同样的 if，
// 而"要不要画网格"其实是一次调用级的选择，不是图种的知识。
enum class SinkChannel : std::uint8_t { Content, Grid, Axis, Legend, Title };

class Sink {
public:
    virtual ~Sink();

    // 在格坐标处写一个字符。
    virtual void put(Point at, char32_t cp, const Style& style) = 0;
    // 一段文本，起点是左上格；越界由实现自行裁剪。
    virtual void text(Point at, std::string_view value, const Style& style) = 0;
    // 两端都是格坐标，含端点。
    virtual void line(Point a, Point b, LineStyle kind, const Style& style) = 0;

    // 通道标记（成对调用）。默认实现是空操作：Canvas 落笔没有"整段丢弃"
    // 的需求——调用方本来就能选择不调 draw_xxx。
    virtual void enter_channel(SinkChannel /*channel*/) {}
    virtual void leave_channel() {}
};

// RAII 版通道标记：异常/提前 return 都能正确复位通道。
class ChannelScope final {
public:
    ChannelScope(Sink& sink, SinkChannel channel) noexcept : sink_(sink) {
        sink_.enter_channel(channel);
    }
    ~ChannelScope() { sink_.leave_channel(); }
    ChannelScope(const ChannelScope&) = delete;
    ChannelScope& operator=(const ChannelScope&) = delete;
    ChannelScope(ChannelScope&&) = delete;
    ChannelScope& operator=(ChannelScope&&) = delete;

private:
    Sink& sink_;
};

}  // namespace termchart::layout

#endif  // TERMCHART_LAYOUT_SINK_HPP
