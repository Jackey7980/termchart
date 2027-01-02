// @concept C-02 —— 本文件落地：格式绑定（按格式模板渲染值）
// format_binding.hpp.hpp —— 格式绑定
// 本文件：按格式模板渲染值。
#ifndef TERMCHART_WIDGET_BINDING_FORMAT_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_FORMAT_BINDING_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::binding {

// 格式绑定：在值两侧加前后缀。
class FormatBinding {
public:
    // 用前后缀构造。
    FormatBinding(std::string prefix, std::string suffix) : prefix_(std::move(prefix)), suffix_(std::move(suffix)) {}
    // 格式化一个值。
    std::string format(std::string_view value) const { return prefix_ + std::string(value) + suffix_; }
private:
    std::string prefix_, suffix_;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_FORMAT_BINDING_HPP
