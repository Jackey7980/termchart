// @concept C-11 —— 本文件落地：文档存储（按 id 登记与检索文档）
// document_store.hpp —— 文档存储
//   调用：DocumentStore::add()/find()/remove()/size()（登记一个文档；同名返回 false）；查询文档指针；不存在返回 nullptr。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_DOCUMENT_STORE_HPP
#define TERMCHART_APP_DOC_DOCUMENT_STORE_HPP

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

// 文档存储：id 到文档的映射，只存指针不拥有。
class DocumentStore {
public:
    // 登记一个文档；同名返回 false。
    bool add(std::string_view id, const void* doc) {
        return docs_.emplace(std::string(id), doc).second;
    }
    // 查询文档指针；不存在返回 nullptr。
    const void* find(std::string_view id) const {
        auto it = docs_.find(std::string(id));
        return it == docs_.end() ? nullptr : it->second;
    }
    // 移除一个文档；不存在返回 false。
    bool remove(std::string_view id) { return docs_.erase(std::string(id)) != 0; }
    // 已登记文档数。
    std::size_t size() const noexcept { return docs_.size(); }
private:
    std::unordered_map<std::string, const void*> docs_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_DOCUMENT_STORE_HPP
