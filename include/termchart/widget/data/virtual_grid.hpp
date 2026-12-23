// @concept C-01 C-11
// virtual_grid.hpp —— 虚拟化网格
#ifndef TERMCHART_WIDGET_DATA_VIRTUAL_GRID_HPP
#define TERMCHART_WIDGET_DATA_VIRTUAL_GRID_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(VirtualGridComponent, "virtual_grid", Grid, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_VIRTUAL_GRID_HPP
