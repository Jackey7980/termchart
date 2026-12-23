// @concept C-01 C-02 C-12
// percent_input.hpp —— 百分比输入
#ifndef TERMCHART_WIDGET_FORM_PERCENT_INPUT_HPP
#define TERMCHART_WIDGET_FORM_PERCENT_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(PercentInputComponent, "percent_input", TextBox, Value, 'B', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_PERCENT_INPUT_HPP
