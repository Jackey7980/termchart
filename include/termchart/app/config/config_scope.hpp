// @concept C-02 —— 本文件落地：配置作用域栈（按词法作用域读写配置，内层遮蔽外层）
// config_scope.hpp —— 配置作用域栈
//   调用：ConfigScope::push()/pop()/set()/get()/depth()（开一个新作用域层）；关闭最内层作用域。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_SCOPE_HPP
#define TERMCHART_APP_CONFIG_CONFIG_SCOPE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::config {

// 配置作用域栈：push 开新层，pop 退回上层；查询自顶向下。
class ConfigScope {
public:
    // 开一个新作用域层。
    void push() { scopes_.emplace_back(); }
    // 关闭最内层作用域。
    void pop() { if (!scopes_.empty()) scopes_.pop_back(); }
    // 在当前层写入键值。
    void set(std::string key, std::string value) {
        if (scopes_.empty()) push();
        scopes_.back()[std::move(key)] = std::move(value);
    }
    // 自顶向下查询，命中即返回；未命中返回空串。
    std::string get(std::string_view key) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(std::string(key));
            if (found != it->end()) return found->second;
        }
        return {};
    }
    // 当前层数。
    std::size_t depth() const noexcept { return scopes_.size(); }
private:
    std::vector<std::unordered_map<std::string, std::string>> scopes_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_SCOPE_HPP
