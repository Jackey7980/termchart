// @concept C-01 C-11
// kpi_board.hpp —— KPI 看板
#ifndef TERMCHART_WIDGET_DATA_KPI_BOARD_HPP
#define TERMCHART_WIDGET_DATA_KPI_BOARD_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(KpiBoardComponent, "kpi_board", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_KPI_BOARD_HPP
