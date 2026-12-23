// @concept C-01 C-02 C-12
// key_value_editor.hpp —— 键值编辑器
#ifndef TERMCHART_WIDGET_FORM_KEY_VALUE_EDITOR_HPP
#define TERMCHART_WIDGET_FORM_KEY_VALUE_EDITOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(KeyValueEditorComponent, "key_value_editor", Generic, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_KEY_VALUE_EDITOR_HPP
