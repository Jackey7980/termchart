// @concept C-01 C-11
// command_bar.hpp —— 命令栏
#ifndef TERMCHART_WIDGET_NAV_COMMAND_BAR_HPP
#define TERMCHART_WIDGET_NAV_COMMAND_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(CommandBarComponent, "command_bar", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_COMMAND_BAR_HPP
