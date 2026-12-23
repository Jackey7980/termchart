// @concept C-10 C-11
// search_bar.hpp —— 搜索栏
#ifndef TERMCHART_WIDGET_TEXT_SEARCH_BAR_HPP
#define TERMCHART_WIDGET_TEXT_SEARCH_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(SearchBarComponent, "search_bar", SearchBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_SEARCH_BAR_HPP
