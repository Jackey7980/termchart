// @concept C-01 C-11
// hex_viewer.hpp —— 十六进制查看器
#ifndef TERMCHART_WIDGET_DATA_HEX_VIEWER_HPP
#define TERMCHART_WIDGET_DATA_HEX_VIEWER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(HexViewerComponent, "hex_viewer", List, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_HEX_VIEWER_HPP
