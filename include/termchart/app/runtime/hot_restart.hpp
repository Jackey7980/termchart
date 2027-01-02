// @concept C-07 —— 本文件落地：热重启状态（记录重启次数与待恢复标记）
// hot_restart.hpp —— 热重启状态
//   调用：HotRestart::request()/complete()/generation()/restoring()（请求一次重启，代际 +1）；标记恢复完成。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_HOT_RESTART_HPP
#define TERMCHART_APP_RUNTIME_HOT_RESTART_HPP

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

// 热重启状态：追踪重启代际与恢复进度。
class HotRestart {
public:
    // 请求一次重启，代际 +1。
    void request() noexcept { ++generation_; restoring_ = true; }
    // 标记恢复完成。
    void complete() noexcept { restoring_ = false; }
    // 当前代际。
    std::uint32_t generation() const noexcept { return generation_; }
    // 是否正在恢复。
    bool restoring() const noexcept { return restoring_; }
private:
    std::uint32_t generation_ = 0;
    bool restoring_ = false;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_HOT_RESTART_HPP
