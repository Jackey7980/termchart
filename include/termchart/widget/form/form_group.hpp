// @concept C-01 C-02 C-12
// form_group.hpp —— 表单分组
#ifndef TERMCHART_WIDGET_FORM_FORM_GROUP_HPP
#define TERMCHART_WIDGET_FORM_FORM_GROUP_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(FormGroupComponent, "form_group", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_FORM_GROUP_HPP
