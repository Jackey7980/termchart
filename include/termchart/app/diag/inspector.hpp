// @concept C-12 —— 本文件落地：状态检查器（按名字登记可检查的状态快照）
// inspector.hpp —— 状态检查器
//   调用：Inspector::set()/get()/size()（更新一个状态快照）；读取状态；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_INSPECTOR_HPP
#define TERMCHART_APP_DIAG_INSPECTOR_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 状态检查器：名字到状态文本的映射。
class Inspector {
public:
    // 更新一个状态快照。
    void set(std::string_view name, std::string value) { states_[std::string(name)] = std::move(value); }
    // 读取状态；不存在返回空串。
    std::string_view get(std::string_view name) const {
        auto it = states_.find(std::string(name));
        return it == states_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 状态数。
    std::size_t size() const noexcept { return states_.size(); }
private:
    std::unordered_map<std::string, std::string> states_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_INSPECTOR_HPP
