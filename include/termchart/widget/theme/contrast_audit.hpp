// @concept C-06 —— 本文件落地：对比度审计（计算两灰度级的对比度）
// contrast_audit.hpp —— 对比度审计
//   调用：ContrastAudit::luminance()/ratio()（8 位灰度到相对亮度（简化线性化））；计算对比度（较亮者/较暗者）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_CONTRAST_AUDIT_HPP
#define TERMCHART_WIDGET_THEME_CONTRAST_AUDIT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>
#include <cmath>

namespace termchart::widget::theme {

// 对比度审计：按 WCAG 相对亮度计算对比度。
class ContrastAudit {
public:
    // 8 位灰度到相对亮度（简化线性化）。
    static double luminance(unsigned char gray) {
        double c = gray / 255.0;
        return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    }
    // 计算对比度（较亮者/较暗者）。
    static double ratio(unsigned char a, unsigned char b) {
        double la = luminance(a), lb = luminance(b);
        double hi = la > lb ? la : lb, lo = la > lb ? lb : la;
        return (hi + 0.05) / (lo + 0.05);
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_CONTRAST_AUDIT_HPP
