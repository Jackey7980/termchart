// @concept C-11
// chart_widget.hpp —— 图表挂载件
#ifndef TERMCHART_WIDGET_CHART_CHART_WIDGET_HPP
#define TERMCHART_WIDGET_CHART_CHART_WIDGET_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::chart {
TERMCHART_WIDGET_COMPONENT(ChartWidgetComponent, "chart_widget", Generic, ChildrenText, 'A', ChartBehavior)
}  // namespace termchart::kit::widget::chart
#endif  // TERMCHART_WIDGET_CHART_CHART_WIDGET_HPP
