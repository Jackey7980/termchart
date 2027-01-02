// @concept C-01 —— 本文件落地：插槽标记（以字符串名表示插槽）
// slot.hpp.hpp —— 插槽标记
// 本文件：以字符串名表示插槽。
#ifndef TERMCHART_WIDGET_CORE_SLOT_HPP
#define TERMCHART_WIDGET_CORE_SLOT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 插槽标记：插槽名。
class Slot {
public:
    // 用名字构造。
    explicit Slot(std::string name) : name_(std::move(name)) {}
    // 插槽名。
    const std::string& name() const noexcept { return name_; }
private:
    std::string name_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_SLOT_HPP
