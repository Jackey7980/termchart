// @concept C-01
// test_id.hpp.hpp —— 测试标识
// 手工填实：保存测试用标识字符串。
#ifndef TERMCHART_WIDGET_CORE_TEST_ID_HPP
#define TERMCHART_WIDGET_CORE_TEST_ID_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::widget::core {

// 测试标识：测试中用于定位组件的字符串。
class TestId {
public:
    // 用标识构造。
    explicit TestId(std::string id) : id_(std::move(id)) {}
    // 标识字符串。
    const std::string& id() const noexcept { return id_; }
private:
    std::string id_;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_TEST_ID_HPP
