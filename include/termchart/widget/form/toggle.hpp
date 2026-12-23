// @concept C-01 C-02 C-12
// toggle.hpp —— 切换
#ifndef TERMCHART_WIDGET_FORM_TOGGLE_HPP
#define TERMCHART_WIDGET_FORM_TOGGLE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(ToggleComponent, "toggle", Switch, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_TOGGLE_HPP
