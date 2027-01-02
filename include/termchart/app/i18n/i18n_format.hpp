// @concept C-12 —— 本文件落地：消息格式化（把 {0} 占位符替换为参数）
// format.hpp —— 消息格式化
//   调用：MessageFormat::format()（用参数列表格式化模板）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_FORMAT_HPP
#define TERMCHART_APP_I18N_FORMAT_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::i18n {

// 消息格式化：按顺序替换 {0}、{1} 等占位符。
class MessageFormat {
public:
    // 用参数列表格式化模板。
    static std::string format(std::string_view tmpl, const std::vector<std::string>& args) {
        std::string out;
        for (std::size_t i = 0; i < tmpl.size(); ++i) {
            if (tmpl[i]=='{' && i+2<tmpl.size() && tmpl[i+1]>='0' && tmpl[i+1]<='9' && tmpl[i+2]=='}') {
                std::size_t idx = static_cast<std::size_t>(tmpl[i+1]-'0');
                if (idx < args.size()) out.append(args[idx]);
                i += 2;
            } else {
                out.push_back(tmpl[i]);
            }
        }
        return out;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_FORMAT_HPP
