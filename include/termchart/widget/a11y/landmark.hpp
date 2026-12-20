// @concept C-12
// landmark.hpp.hpp —— 地标标记
// 手工填实：保存地标角色名。
#ifndef TERMCHART_WIDGET_A11Y_LANDMARK_HPP
#define TERMCHART_WIDGET_A11Y_LANDMARK_HPP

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

// 地标标记：角色名。
class Landmark {
public:
    // 用角色名构造。
    explicit Landmark(std::string role) : role_(std::move(role)) {}
    // 角色名。
    const std::string& role() const noexcept { return role_; }
private:
    std::string role_;
};

}  // namespace termchart::kit::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_LANDMARK_HPP
