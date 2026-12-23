// @concept C-11
// chart_panel.hpp —— 图表面板
#ifndef TERMCHART_WIDGET_CHART_CHART_PANEL_HPP
#define TERMCHART_WIDGET_CHART_CHART_PANEL_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::chart {
TERMCHART_WIDGET_COMPONENT(ChartPanelComponent, "chart_panel", Group, ChildrenText, 'A', ChartBehavior)
}  // namespace termchart::kit::widget::chart
#endif  // TERMCHART_WIDGET_CHART_CHART_PANEL_HPP
