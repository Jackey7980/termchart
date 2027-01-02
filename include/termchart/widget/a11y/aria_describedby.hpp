// @concept C-12 —— 本文件落地：ARIA 描述引用（保存描述元素的 id）
// aria_describedby.hpp —— ARIA 描述引用
//   调用：AriaDescribedby::set()/id()（设置描述元素 id）；描述元素 id。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_ARIA_DESCRIBEDBY_HPP
#define TERMCHART_WIDGET_A11Y_ARIA_DESCRIBEDBY_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::a11y {

// ARIA 描述引用：元素 id。
class AriaDescribedby {
public:
    // 设置描述元素 id。
    void set(std::string_view id) { id_ = id; }
    // 描述元素 id。
    std::string_view id() const noexcept { return id_; }
private:
    std::string id_;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_ARIA_DESCRIBEDBY_HPP
