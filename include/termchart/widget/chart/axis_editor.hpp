// @concept C-11
// axis_editor.hpp —— 坐标轴编辑器
#ifndef TERMCHART_WIDGET_CHART_AXIS_EDITOR_HPP
#define TERMCHART_WIDGET_CHART_AXIS_EDITOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::chart {
TERMCHART_WIDGET_COMPONENT(AxisEditorComponent, "axis_editor", Generic, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::chart
#endif  // TERMCHART_WIDGET_CHART_AXIS_EDITOR_HPP
