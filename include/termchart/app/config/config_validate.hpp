// @concept C-02 —— 本文件落地：配置校验器（按模式检查配置表，产出缺失与类型错误）
// config_validate.hpp —— 配置校验器
//   调用：ConfigValidate::is_integer()/check_value()（判断字符串是否为十进制整数（允许前置负号））；检查单个值是否符合类型；返回空串表示合法。
//   拒绝：条件不满足返回 false；空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_VALIDATE_HPP
#define TERMCHART_APP_CONFIG_CONFIG_VALIDATE_HPP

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

// 校验错误：字段名与人类可读原因。
struct ValidationError {
    std::string field;
    std::string reason;
};

// 配置校验器：判断值是否符合字段类型。
class ConfigValidate {
public:
    // 判断字符串是否为十进制整数（允许前置负号）。
    static bool is_integer(std::string_view s) noexcept {
        if (s.empty()) return false;
        std::size_t i = (s.front() == '-') ? 1 : 0;
        if (i == s.size()) return false;
        for (; i < s.size(); ++i) if (s[i] < '0' || s[i] > '9') return false;
        return true;
    }
    // 检查单个值是否符合类型；返回空串表示合法。
    static std::string check_value(int type, std::string_view value) {
        if (type == 1 && !is_integer(value)) return "not an integer";
        if (type == 2 && value != "true" && value != "false") return "not a boolean";
        return {};
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_VALIDATE_HPP
