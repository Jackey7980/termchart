// @concept C-07 —— 本文件落地：参数模式（声明命令参数是否必填）
// args_schema.hpp —— 参数模式
//   调用：ArgsSchema::add()/find()（登记一个参数）；查询参数模式；未登记返回 nullptr。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_ARGS_SCHEMA_HPP
#define TERMCHART_APP_COMMAND_ARGS_SCHEMA_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::command {

// 参数模式：是否必填。
struct ArgSchema { bool required = false; std::string default_value; };

// 参数模式表：名字到模式。
class ArgsSchema {
public:
    // 登记一个参数。
    void add(std::string_view name, ArgSchema schema) { args_[std::string(name)] = std::move(schema); }
    // 查询参数模式；未登记返回 nullptr。
    const ArgSchema* find(std::string_view name) const {
        auto it = args_.find(std::string(name));
        return it == args_.end() ? nullptr : &it->second;
    }
private:
    std::unordered_map<std::string, ArgSchema> args_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_ARGS_SCHEMA_HPP
