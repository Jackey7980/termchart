// @concept C-11
// empty_state.hpp —— 空状态占位
#ifndef TERMCHART_WIDGET_ATOM_EMPTY_STATE_HPP
#define TERMCHART_WIDGET_ATOM_EMPTY_STATE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::atom {
TERMCHART_WIDGET_COMPONENT(EmptyStateComponent, "empty_state", Generic, Text, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::atom
#endif  // TERMCHART_WIDGET_ATOM_EMPTY_STATE_HPP
