// @concept C-07 —— 本文件落地：Actor 消息处理器（持有邮箱与处理函数，逐个处理消息）
// actor.hpp —— Actor 消息处理器
//   调用：Actor::Actor()/post()/step()/pending()（用处理函数构造）；投递一条消息到队尾。
//   拒绝：条件不满足返回 false；空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_ACTOR_HPP
#define TERMCHART_APP_RUNTIME_ACTOR_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// Actor：封装一个消息处理函数与待处理队列。
class Actor {
public:
    // 用处理函数构造。
    explicit Actor(std::function<void(std::string_view)> handler) : handler_(std::move(handler)) {}
    // 投递一条消息到队尾。
    void post(std::string msg) { queue_.emplace_back(std::move(msg)); }
    // 处理队首一条消息；队列空返回 false。
    bool step() {
        if (queue_.empty()) return false;
        std::string msg = std::move(queue_.front());
        queue_.erase(queue_.begin());
        if (handler_) handler_(msg);
        return true;
    }
    // 待处理消息数。
    std::size_t pending() const noexcept { return queue_.size(); }
private:
    std::function<void(std::string_view)> handler_;
    std::vector<std::string> queue_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_ACTOR_HPP
