// @concept C-01 C-11
// cell_renderer.hpp —— 单元格渲染器
#ifndef TERMCHART_WIDGET_DATA_CELL_RENDERER_HPP
#define TERMCHART_WIDGET_DATA_CELL_RENDERER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(CellRendererComponent, "cell_renderer", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_CELL_RENDERER_HPP
