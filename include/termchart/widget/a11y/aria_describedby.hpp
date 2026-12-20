// @concept C-12
// aria_describedby.hpp.hpp —— ARIA 描述引用
// 手工填实：保存描述元素的 id。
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

namespace termchart::kit::widget::a11y {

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

}  // namespace termchart::kit::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_ARIA_DESCRIBEDBY_HPP
