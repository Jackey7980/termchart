// @concept C-01 —— 本文件落地：测试标识（保存测试用标识字符串）
// test_id.hpp —— 测试标识
//   调用：TestId::TestId()/id()（用标识构造）；标识字符串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::core {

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

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_TEST_ID_HPP
