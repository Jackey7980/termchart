// @concept C-11 —— 本文件落地：最近文件列表（保存最近打开的文档路径，容量受限）
// recents.hpp —— 最近文件列表
//   调用：Recents::Recents()/touch()/at()/size()（用容量构造）；记录一个路径；重复路径先移除再置顶。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_RECENTS_HPP
#define TERMCHART_APP_DOC_RECENTS_HPP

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

// 最近文件列表：新路径置顶，超过容量裁剪尾部。
class Recents {
public:
    // 用容量构造。
    explicit Recents(std::size_t capacity) : capacity_(capacity ? capacity : 1) {}
    // 记录一个路径；重复路径先移除再置顶。
    void touch(std::string_view path) {
        auto it = paths_.begin();
        for (; it != paths_.end(); ++it) if (*it == path) break;
        if (it != paths_.end()) paths_.erase(it);
        paths_.insert(paths_.begin(), std::string(path));
        if (paths_.size() > capacity_) paths_.resize(capacity_);
    }
    // 读取第 i 个最近路径；越界返回空串。
    std::string_view at(std::size_t i) const {
        return i < paths_.size() ? std::string_view(paths_[i]) : std::string_view{};
    }
    // 当前条目数。
    std::size_t size() const noexcept { return paths_.size(); }
private:
    std::size_t capacity_;
    std::vector<std::string> paths_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_RECENTS_HPP
