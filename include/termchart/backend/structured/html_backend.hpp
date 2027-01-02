// html_backend —— 把 Document 块转成 HTML 输出（转义/标签见正文各函数）。
// 拒绝：未闭合/未知块降级为纯文本；出错：不抛异常，缺失属性按空串输出。
// backend/structured/html_backend.hpp —— Document → HTML
#ifndef TERMCHART_BACKEND_STRUCTURED_HTML_BACKEND_HPP
#define TERMCHART_BACKEND_STRUCTURED_HTML_BACKEND_HPP

#include "termchart/backend/structured/backend.hpp"

namespace termchart::backend::structured {

class HtmlBackend final : public StructuredBackend {
public:
    void render(const document::Document& doc) override;
};

}  // namespace termchart::backend::structured

#endif  // TERMCHART_BACKEND_STRUCTURED_HTML_BACKEND_HPP
