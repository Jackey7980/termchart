// markdown_backend —— 把 Document 块转成 Markdown 文本（逐行语义见正文）。
// 拒绝：无；出错：不抛异常，未知块按段落文本输出。
// backend/structured/markdown_backend.hpp —— Document → Markdown
#ifndef TERMCHART_BACKEND_STRUCTURED_MARKDOWN_BACKEND_HPP
#define TERMCHART_BACKEND_STRUCTURED_MARKDOWN_BACKEND_HPP

#include "termchart/backend/structured/backend.hpp"

namespace termchart::backend::structured {

class MarkdownBackend final : public StructuredBackend {
public:
    void render(const document::Document& doc) override;
};

}  // namespace termchart::backend::structured

#endif  // TERMCHART_BACKEND_STRUCTURED_MARKDOWN_BACKEND_HPP
