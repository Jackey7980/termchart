// @concept C-11 —— 本文件落地：文档持久化（把文档段落序列化为可写文本）
// persist.hpp —— 文档持久化
//   调用：Persist::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_PERSIST_HPP
#define TERMCHART_APP_DOC_PERSIST_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::doc {

// 文档持久化：段落拼成带 id 头的文本。
class Persist {
public:
    // 序列化：首行 "# <id>"，随后每段一行。
    static std::string serialize(std::string_view id,
                                 const std::vector<std::string>& paragraphs) {
        std::string out{"# "};
        out.append(id).push_back('\n');
        for (const auto& p : paragraphs) out.append(p).push_back('\n');
        return out;
    }
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_PERSIST_HPP
