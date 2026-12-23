// @concept C-01 C-11
// card.hpp —— 数据卡片
#ifndef TERMCHART_WIDGET_DATA_CARD_HPP
#define TERMCHART_WIDGET_DATA_CARD_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(CardComponent, "card", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_CARD_HPP
