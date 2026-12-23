// @concept C-01 C-02 C-12
// checkbox.hpp —— 复选框
#ifndef TERMCHART_WIDGET_FORM_CHECKBOX_HPP
#define TERMCHART_WIDGET_FORM_CHECKBOX_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(CheckboxComponent, "checkbox", Checkbox, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_CHECKBOX_HPP
