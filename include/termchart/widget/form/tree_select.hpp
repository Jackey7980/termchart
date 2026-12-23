// @concept C-01 C-02 C-12
// tree_select.hpp —— 树选择
#ifndef TERMCHART_WIDGET_FORM_TREE_SELECT_HPP
#define TERMCHART_WIDGET_FORM_TREE_SELECT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(TreeSelectComponent, "tree_select", TreeItem, ChildrenText, 'A', TreeBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_TREE_SELECT_HPP
