// @concept C-12
// catalog.hpp —— 组件目录检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_CATALOG_HPP
#define TERMCHART_WIDGET_DEVTOOLS_CATALOG_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(CatalogComponent, "catalog", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_CATALOG_HPP
