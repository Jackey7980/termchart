// @concept C-07 —— 本文件落地：命令注册、作用域与撤销栈（S12.2，header-only）
// registry.hpp —— 命令注册、作用域与撤销栈（S12.2，header-only）
//   调用：Registry::add()/invoke()/undo()/size()/undo_depth()。
//   拒绝：条件不满足返回 false；空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_REGISTRY_HPP
#define TERMCHART_APP_COMMAND_REGISTRY_HPP

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace termchart::app::command {

struct Command {
    std::string id;
    std::function<void()> execute;
    std::function<void()> undo;
    std::uint8_t scope = 0;  // 0 = 全局；非 0 = 作用域 id
};

class Registry {
public:
    bool add(Command command) noexcept {
        if (command.id.empty() || !command.execute || commands_.count(command.id) != 0) {
            return false;
        }
        commands_.emplace(command.id, std::move(command));
        return true;
    }
    bool invoke(const std::string& id, std::uint8_t scope) noexcept {
        auto it = commands_.find(id);
        if (it == commands_.end() || it->second.scope > scope) {
            return false;
        }
        it->second.execute();
        if (it->second.undo) {
            undo_stack_.push_back(id);  // 只有可逆命令进撤销栈
        }
        return true;
    }
    bool undo() noexcept {
        if (undo_stack_.empty()) return false;
        const std::string id = undo_stack_.back();
        undo_stack_.pop_back();
        auto it = commands_.find(id);
        if (it == commands_.end() || !it->second.undo) return false;
        it->second.undo();
        return true;
    }
    [[nodiscard]] std::size_t size() const noexcept { return commands_.size(); }
    [[nodiscard]] std::size_t undo_depth() const noexcept { return undo_stack_.size(); }

private:
    std::unordered_map<std::string, Command> commands_;
    std::vector<std::string> undo_stack_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_REGISTRY_HPP
