// context.hpp —— 图表绘制上下文（DrawContext）
//
// 从 `chart.hpp` 独立出来（一个上下文、一个基类、一个系列类型，各自成文件）：
// 上下文描述"这一次绘制用什么开关和样式"，与 `Chart` 基类解耦后，GUI 侧与
// 文档导出路径可以构造自己的上下文（例如不画轴、不画标题、只用网格），
// 而不必继承或伪造一个 Chart。
//
// 所有开关默认与既有行为一致（全开），因此老调用点只需 `DrawContext{canvas}`。
#ifndef TERMCHART_CHART_CONTEXT_HPP
#define TERMCHART_CHART_CONTEXT_HPP

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/style.hpp"
#include "termchart/export.hpp"

namespace termchart::chart {

// 一次绘制"画什么、用什么样式"的开关。刻意与 Canvas 解耦：
// `Chart::draw` 把它交给 to_scene 的 SceneSink，由 sink 按通道整段丢弃/换样式，
// 图种自己不需要写 `if (opts.draw_grid)`。
struct SceneOptions {
    bool draw_title = true;
    bool draw_axes = true;
    bool draw_grid = true;
    bool draw_legend = true;

    // 样式覆盖：`fg()` 为 None 时图表用各自的默认配色（网格是暗灰、轴是默认前景）。
    Style grid_style{};
    Style axis_style{};
};

struct DrawContext : SceneOptions {
    canvas::Canvas& canvas;

    // 非 explicit：`chart.draw({canvas})` 与 `DrawContext ctx{canvas}` 都要能写。
    // 继承之后不再是聚合类型，聚合初始化 `{canvas}` 会去匹配这个构造函数。
    DrawContext(canvas::Canvas& target) noexcept : canvas(target) {}
};

}  // namespace termchart::chart

#endif  // TERMCHART_CHART_CONTEXT_HPP
