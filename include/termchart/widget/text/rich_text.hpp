// @concept C-10 C-11
// rich_text.hpp —— 富文本
#ifndef TERMCHART_WIDGET_TEXT_RICH_TEXT_HPP
#define TERMCHART_WIDGET_TEXT_RICH_TEXT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(RichTextComponent, "rich_text", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_RICH_TEXT_HPP
