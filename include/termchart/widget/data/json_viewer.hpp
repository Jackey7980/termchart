// @concept C-01 C-11
// json_viewer.hpp —— JSON 查看器
#ifndef TERMCHART_WIDGET_DATA_JSON_VIEWER_HPP
#define TERMCHART_WIDGET_DATA_JSON_VIEWER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(JsonViewerComponent, "json_viewer", List, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_JSON_VIEWER_HPP
