// @concept C-11
// progress.hpp —— 进度条（连续值）
#ifndef TERMCHART_WIDGET_ATOM_PROGRESS_HPP
#define TERMCHART_WIDGET_ATOM_PROGRESS_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::atom {
TERMCHART_WIDGET_COMPONENT(ProgressComponent, "progress", Generic, Text, 'A', ContinuousBehavior)
}  // namespace termchart::kit::widget::atom
#endif  // TERMCHART_WIDGET_ATOM_PROGRESS_HPP
