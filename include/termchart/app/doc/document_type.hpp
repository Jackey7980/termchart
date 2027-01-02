// @concept C-11 —— 本文件落地：文档类型（按扩展名推断文档类型）
// document_type.hpp —— 文档类型
//   调用：DocumentType::infer()（从扩展名（含点或不含点）推断类型）。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_DOCUMENT_TYPE_HPP
#define TERMCHART_APP_DOC_DOCUMENT_TYPE_HPP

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

// 文档类型：纯文本、Markdown、CSV。
enum class DocType : std::uint8_t { Text, Markdown, Csv, Unknown };

// 文档类型推断：按文件扩展名。
class DocumentType {
public:
    // 从扩展名（含点或不含点）推断类型。
    static DocType infer(std::string_view ext) {
        if (!ext.empty() && ext.front() == '.') ext.remove_prefix(1);
        if (ext == "md") return DocType::Markdown;
        if (ext == "csv") return DocType::Csv;
        if (ext == "txt") return DocType::Text;
        return DocType::Unknown;
    }
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_DOCUMENT_TYPE_HPP
