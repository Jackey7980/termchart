// @concept C-11
// sparkline.hpp —— 迷你走势图
#ifndef TERMCHART_WIDGET_ATOM_SPARKLINE_HPP
#define TERMCHART_WIDGET_ATOM_SPARKLINE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::atom {
TERMCHART_WIDGET_COMPONENT(SparklineComponent, "sparkline", Generic, Text, 'A', ChartBehavior)
}  // namespace termchart::kit::widget::atom
#endif  // TERMCHART_WIDGET_ATOM_SPARKLINE_HPP
