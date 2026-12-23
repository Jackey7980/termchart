// @concept C-12
// theme.hpp —— 主题检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_THEME_HPP
#define TERMCHART_WIDGET_DEVTOOLS_THEME_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(ThemeComponent, "theme", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_THEME_HPP
