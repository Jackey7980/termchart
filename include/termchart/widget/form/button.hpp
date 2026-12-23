// @concept C-01 C-02 C-12
// button.hpp —— 按钮（Push 行为：按下/释放，按 label 宽测量）
#ifndef TERMCHART_WIDGET_FORM_BUTTON_HPP
#define TERMCHART_WIDGET_FORM_BUTTON_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(ButtonComponent, "button", Button, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_BUTTON_HPP
