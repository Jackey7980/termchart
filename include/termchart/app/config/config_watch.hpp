// @concept C-02 —— 本文件落地：配置变更监听（登记基线快照并检测变化的键）
// config_watch.hpp —— 配置变更监听
//   调用：ConfigWatch::reset()/void()（用当前快照作为基线）；检测变化；对每个增删改的键调用回调。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_WATCH_HPP
#define TERMCHART_APP_CONFIG_CONFIG_WATCH_HPP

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

// 配置监听器：记录上次快照，detect 时通知变化的键。
class ConfigWatch {
public:
    // 用当前快照作为基线。
    void reset(const std::unordered_map<std::string, std::string>& snapshot) {
        baseline_ = snapshot;
    }
    // 检测变化；对每个增删改的键调用回调。
    void detect(const std::unordered_map<std::string, std::string>& snapshot,
                void (*on_change)(std::string_view key)) const {
        if (!on_change) return;
        for (const auto& [k, v] : snapshot) {
            auto it = baseline_.find(k);
            if (it == baseline_.end() || it->second != v) on_change(k);
        }
        for (const auto& [k, _] : baseline_) {
            if (snapshot.find(k) == snapshot.end()) on_change(k);
        }
    }
private:
    std::unordered_map<std::string, std::string> baseline_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_WATCH_HPP
