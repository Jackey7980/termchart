// @concept C-01 C-02 C-12
// currency_input.hpp —— 货币输入
#ifndef TERMCHART_WIDGET_FORM_CURRENCY_INPUT_HPP
#define TERMCHART_WIDGET_FORM_CURRENCY_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(CurrencyInputComponent, "currency_input", TextBox, Value, 'B', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_CURRENCY_INPUT_HPP
