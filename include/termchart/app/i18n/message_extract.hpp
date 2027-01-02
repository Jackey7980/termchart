// @concept C-12 —— 本文件落地：消息抽取（按模式从文本抽取 msgid）
// message_extract.hpp —— 消息抽取
//   调用：MessageExtract::extract()（抽取所有以标记开头的 quoted 字符串）。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_MESSAGE_EXTRACT_HPP
#define TERMCHART_APP_I18N_MESSAGE_EXTRACT_HPP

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

// 消息抽取：按引号抽取 msgid。
class MessageExtract {
public:
    // 抽取所有以标记开头的 quoted 字符串。
    static std::vector<std::string> extract(std::string_view text, std::string_view marker) {
        std::vector<std::string> out;
        std::size_t pos = 0;
        while ((pos = text.find(marker, pos)) != std::string_view::npos) {
            std::size_t q1 = text.find('"', pos);
            if (q1 == std::string_view::npos) break;
            std::size_t q2 = text.find('"', q1 + 1);
            if (q2 == std::string_view::npos) break;
            out.emplace_back(text.substr(q1 + 1, q2 - q1 - 1));
            pos = q2 + 1;
        }
        return out;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_MESSAGE_EXTRACT_HPP
