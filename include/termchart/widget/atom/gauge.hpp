// @concept C-11
// gauge.hpp —— 仪表盘（连续值）
#ifndef TERMCHART_WIDGET_ATOM_GAUGE_HPP
#define TERMCHART_WIDGET_ATOM_GAUGE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::atom {
TERMCHART_WIDGET_COMPONENT(GaugeComponent, "gauge", Generic, Text, 'A', ContinuousBehavior)
}  // namespace termchart::kit::widget::atom
#endif  // TERMCHART_WIDGET_ATOM_GAUGE_HPP
