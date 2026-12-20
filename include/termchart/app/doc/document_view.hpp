// @concept C-11
// document_view.hpp.hpp —— 文档视图
// 手工填实：把文档 id 与滚动状态绑定成一个视图。
#ifndef TERMCHART_APP_DOC_DOCUMENT_VIEW_HPP
#define TERMCHART_APP_DOC_DOCUMENT_VIEW_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::kit::app::doc {

// 文档视图：指向一个文档 id，带独立滚动位置。
struct DocumentView {
    std::string document_id;  // 绑定的文档 id
    std::size_t scroll_row = 0;  // 视图自己的滚动行
    bool focused = false;        // 是否获得焦点
};

}  // namespace termchart::kit::app::doc

#endif  // TERMCHART_APP_DOC_DOCUMENT_VIEW_HPP
