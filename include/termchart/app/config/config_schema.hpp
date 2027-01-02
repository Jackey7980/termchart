// @concept C-02 —— 本文件落地：配置字段模式（声明一个配置字段的类型与是否必填）
// config_schema.hpp —— 配置字段模式
//   调用：ConfigSchema::add()/find()/required_count()（登记一个字段，返回是否成功（同名覆盖返回 false））；查询字段模式；不存在返回 nullptr。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_SCHEMA_HPP
#define TERMCHART_APP_CONFIG_CONFIG_SCHEMA_HPP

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

// 字段类型：字符串、整数、布尔。
enum class FieldType : std::uint8_t { String, Integer, Boolean };

// 字段模式：默认值与必填标志。
struct FieldSchema {
    FieldType type = FieldType::String;
    std::string default_value;
    bool required = false;
};

// 配置模式：字段名到模式的映射。
class ConfigSchema {
public:
    // 登记一个字段，返回是否成功（同名覆盖返回 false）。
    bool add(std::string_view name, FieldSchema schema) {
        return fields_.emplace(std::string(name), std::move(schema)).second;
    }
    // 查询字段模式；不存在返回 nullptr。
    const FieldSchema* find(std::string_view name) const {
        auto it = fields_.find(std::string(name));
        return it == fields_.end() ? nullptr : &it->second;
    }
    // 必填字段数。
    std::size_t required_count() const noexcept {
        std::size_t n = 0;
        for (const auto& [_, s] : fields_) if (s.required) ++n;
        return n;
    }
private:
    std::unordered_map<std::string, FieldSchema> fields_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_SCHEMA_HPP
