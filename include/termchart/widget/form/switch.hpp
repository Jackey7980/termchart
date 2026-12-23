// @concept C-01 C-02 C-12
// switch.hpp —— 开关
#ifndef TERMCHART_WIDGET_FORM_SWITCH_HPP
#define TERMCHART_WIDGET_FORM_SWITCH_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(SwitchComponent, "switch", Switch, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_SWITCH_HPP
