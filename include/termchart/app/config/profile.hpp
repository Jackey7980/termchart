// @concept C-02 —— 本文件落地：配置档（保存命名的配置快照并可切换）
// profile.hpp —— 配置档
//   调用：Profile::use()/active()/values()（切换到指定档；不存在返回 false 且保持当前档）；当前档名；未切换时为空串。
//   拒绝：条件不满足返回 false；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_PROFILE_HPP
#define TERMCHART_APP_CONFIG_PROFILE_HPP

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

// 配置档：名字到键值表的映射，带当前档名。
class Profile {
public:
    // 保存一个档；同名覆盖。
    void save(std::string_view name,
              std::unordered_map<std::string, std::string> values) {
        profiles_[std::string(name)] = std::move(values);
    }
    // 切换到指定档；不存在返回 false 且保持当前档。
    bool use(std::string_view name) {
        auto it = profiles_.find(std::string(name));
        if (it == profiles_.end()) return false;
        active_ = std::string(name);
        return true;
    }
    // 当前档名；未切换时为空串。
    const std::string& active() const noexcept { return active_; }
    // 当前档的配置表；无当前档返回 nullptr。
    const std::unordered_map<std::string, std::string>* values() const {
        auto it = profiles_.find(active_);
        return it == profiles_.end() ? nullptr : &it->second;
    }
private:
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> profiles_;
    std::string active_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_PROFILE_HPP
