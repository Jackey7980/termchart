// @concept C-11 —— 本文件落地：文档对象（持有 id 与有序段落列表的文档模型）
// document.hpp —— 文档对象
//   调用：Document::Document()/append()/size()/at()/id()（用 id 构造空文档）；追加一个段落。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_DOCUMENT_HPP
#define TERMCHART_APP_DOC_DOCUMENT_HPP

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

// 文档：唯一 id 与有序段落文本。
class Document {
public:
    // 用 id 构造空文档。
    explicit Document(std::string id) : id_(std::move(id)) {}
    // 追加一个段落。
    void append(std::string text) { paragraphs_.emplace_back(std::move(text)); }
    // 段落数。
    std::size_t size() const noexcept { return paragraphs_.size(); }
    // 读取某段；越界返回空串。
    std::string_view at(std::size_t i) const {
        return i < paragraphs_.size() ? std::string_view(paragraphs_[i]) : std::string_view{};
    }
    // 文档 id。
    const std::string& id() const noexcept { return id_; }
private:
    std::string id_;
    std::vector<std::string> paragraphs_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_DOCUMENT_HPP
