// @concept C-10 C-11
// editor_diagnostics.hpp —— 诊断
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_DIAGNOSTICS_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_DIAGNOSTICS_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorDiagnosticsComponent, "editor_diagnostics", Alert, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_DIAGNOSTICS_HPP
