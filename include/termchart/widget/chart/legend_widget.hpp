// @concept C-11
// legend_widget.hpp —— 图例件
#ifndef TERMCHART_WIDGET_CHART_LEGEND_WIDGET_HPP
#define TERMCHART_WIDGET_CHART_LEGEND_WIDGET_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::chart {
TERMCHART_WIDGET_COMPONENT(LegendWidgetComponent, "legend_widget", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::chart
#endif  // TERMCHART_WIDGET_CHART_LEGEND_WIDGET_HPP
