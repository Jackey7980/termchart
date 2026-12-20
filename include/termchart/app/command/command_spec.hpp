// @concept C-07
// command.hpp.hpp —— 命令记录
// 手工填实：名字到回调的命令表。
#ifndef TERMCHART_APP_COMMAND_COMMAND_HPP
#define TERMCHART_APP_COMMAND_COMMAND_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::app::command {

// 命令记录：名字到回调。
class Command {
public:
    // 登记一个命令。
    void set(std::string_view name, std::function<void()> fn) { commands_[std::string(name)] = std::move(fn); }
    // 执行命令；未登记返回 false。
    bool run(std::string_view name) const {
        auto it = commands_.find(std::string(name));
        if (it == commands_.end() || !it->second) return false;
        it->second();
        return true;
    }
    // 命令数。
    std::size_t size() const noexcept { return commands_.size(); }
private:
    std::unordered_map<std::string, std::function<void()>> commands_;
};

}  // namespace termchart::kit::app::command

#endif  // TERMCHART_APP_COMMAND_COMMAND_HPP
