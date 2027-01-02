// @concept C-11 —— 本文件落地：关闭守卫（按脏标记决定是否允许关闭）
// close_guard.hpp —— 关闭守卫
//   调用：CloseGuard::block()/unblock()/can_close()/blockers()（增加一个阻塞原因）；解除一个阻塞原因。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_CLOSE_GUARD_HPP
#define TERMCHART_APP_DOC_CLOSE_GUARD_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::doc {

// 关闭守卫：统计阻塞关闭的原因数。
class CloseGuard {
public:
    // 增加一个阻塞原因。
    void block(std::string_view reason) { reasons_[std::string(reason)] = true; }
    // 解除一个阻塞原因。
    void unblock(std::string_view reason) { reasons_.erase(std::string(reason)); }
    // 是否允许关闭。
    bool can_close() const noexcept { return reasons_.empty(); }
    // 阻塞原因数。
    std::size_t blockers() const noexcept { return reasons_.size(); }
private:
    std::unordered_map<std::string, bool> reasons_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_CLOSE_GUARD_HPP
