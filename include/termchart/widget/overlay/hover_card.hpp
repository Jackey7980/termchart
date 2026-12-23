// @concept C-03 C-12
// hover_card.hpp —— 悬停卡片
#ifndef TERMCHART_WIDGET_OVERLAY_HOVER_CARD_HPP
#define TERMCHART_WIDGET_OVERLAY_HOVER_CARD_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(HoverCardComponent, "hover_card", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_HOVER_CARD_HPP
