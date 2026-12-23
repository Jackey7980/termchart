// @concept C-12
// announce.hpp —— 无障碍播报容器
#ifndef TERMCHART_WIDGET_A11Y_ANNOUNCE_HPP
#define TERMCHART_WIDGET_A11Y_ANNOUNCE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::a11y {
TERMCHART_WIDGET_COMPONENT(AnnounceComponent, "announce", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::a11y
#endif  // TERMCHART_WIDGET_A11Y_ANNOUNCE_HPP
