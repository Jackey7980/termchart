// @concept C-01 C-11
// breadcrumb.hpp —— 面包屑
#ifndef TERMCHART_WIDGET_NAV_BREADCRUMB_HPP
#define TERMCHART_WIDGET_NAV_BREADCRUMB_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(BreadcrumbComponent, "breadcrumb", Generic, ChildrenText, 'A', TreeBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_BREADCRUMB_HPP
