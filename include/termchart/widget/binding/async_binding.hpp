// @concept C-02 —— 本文件落地：异步绑定（按请求 id 记录异步结果）
// async_binding.hpp —— 异步绑定
//   调用：AsyncBinding::resolve()/result()（提交一个异步结果）；查询结果；未就绪返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_BINDING_ASYNC_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_ASYNC_BINDING_HPP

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

// 异步绑定：请求 id 到结果。
class AsyncBinding {
public:
    // 提交一个异步结果。
    void resolve(std::uint64_t id, std::string value) { results_[id] = std::move(value); }
    // 查询结果；未就绪返回空串。
    std::string_view result(std::uint64_t id) const {
        auto it = results_.find(id);
        return it == results_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::uint64_t, std::string> results_;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_ASYNC_BINDING_HPP
