// @concept C-01 C-02 C-12
// number_input.hpp —— 数字输入
#ifndef TERMCHART_WIDGET_FORM_NUMBER_INPUT_HPP
#define TERMCHART_WIDGET_FORM_NUMBER_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(NumberInputComponent, "number_input", TextBox, Value, 'B', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_NUMBER_INPUT_HPP
