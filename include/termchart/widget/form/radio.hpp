// @concept C-01 C-02 C-12
// radio.hpp —— 单选框
#ifndef TERMCHART_WIDGET_FORM_RADIO_HPP
#define TERMCHART_WIDGET_FORM_RADIO_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(RadioComponent, "radio", Radio, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_RADIO_HPP
