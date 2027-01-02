// @concept C-07 —— 本文件落地：邮箱（单消费者邮箱，投递与取走分离）
// mailbox.hpp —— 邮箱
//   调用：Mailbox::send()/receive()/has_pending()（投递一条消息）；取走最早一条；空返回空串。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_MAILBOX_HPP
#define TERMCHART_APP_RUNTIME_MAILBOX_HPP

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

// 邮箱：线程安全由调用方保证，此处只做存储。
class Mailbox {
public:
    // 投递一条消息。
    void send(std::string msg) { queue_.emplace_back(std::move(msg)); }
    // 取走最早一条；空返回空串。
    std::string receive() {
        if (queue_.empty()) return {};
        std::string msg = std::move(queue_.front());
        queue_.erase(queue_.begin());
        return msg;
    }
    // 是否有待取消息。
    bool has_pending() const noexcept { return !queue_.empty(); }
private:
    std::vector<std::string> queue_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_MAILBOX_HPP
