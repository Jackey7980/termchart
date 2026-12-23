// @concept C-01 C-11
// master_detail.hpp —— 主从视图
#ifndef TERMCHART_WIDGET_DATA_MASTER_DETAIL_HPP
#define TERMCHART_WIDGET_DATA_MASTER_DETAIL_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(MasterDetailComponent, "master_detail", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_MASTER_DETAIL_HPP
