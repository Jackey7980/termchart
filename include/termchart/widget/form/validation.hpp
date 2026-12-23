// @concept C-01 C-02 C-12
// validation.hpp —— 校验提示
#ifndef TERMCHART_WIDGET_FORM_VALIDATION_HPP
#define TERMCHART_WIDGET_FORM_VALIDATION_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(ValidationComponent, "validation", Alert, Text, 'B', PushBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_VALIDATION_HPP
