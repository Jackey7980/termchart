// @concept C-03 C-12
// sheet.hpp —— 底部抽屉
#ifndef TERMCHART_WIDGET_OVERLAY_SHEET_HPP
#define TERMCHART_WIDGET_OVERLAY_SHEET_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(SheetComponent, "sheet", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_SHEET_HPP
