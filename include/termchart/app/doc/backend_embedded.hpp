// @concept C-11 —— 本文件落地：嵌入后端（把文档内容嵌入内存配置）
// backend_embedded.hpp —— 嵌入后端
//   调用：BackendEmbedded::embed()/read()/size()（加入一个嵌入文档）；读取嵌入文档；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_BACKEND_EMBEDDED_HPP
#define TERMCHART_APP_DOC_BACKEND_EMBEDDED_HPP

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

// 嵌入后端：内存中的键值表，模拟只读文档源。
class BackendEmbedded {
public:
    // 加入一个嵌入文档。
    void embed(std::string_view name, std::string content) { docs_[std::string(name)] = std::move(content); }
    // 读取嵌入文档；不存在返回空串。
    std::string_view read(std::string_view name) const {
        auto it = docs_.find(std::string(name));
        return it == docs_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 嵌入文档数。
    std::size_t size() const noexcept { return docs_.size(); }
private:
    std::unordered_map<std::string, std::string> docs_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_BACKEND_EMBEDDED_HPP
