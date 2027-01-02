// @concept C-11 —— 本文件落地：文件监视（记录被监视路径及其版本戳）
// file_watch.hpp —— 文件监视
//   调用：FileWatch::observe()/stamp()/watching()（登记或更新一个路径的版本戳）；查询版本戳；未监视返回 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_FILE_WATCH_HPP
#define TERMCHART_APP_DOC_FILE_WATCH_HPP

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

// 文件监视：路径到版本戳的映射。
class FileWatch {
public:
    // 登记或更新一个路径的版本戳。
    void observe(std::string_view path, std::uint64_t stamp) { stamps_[std::string(path)] = stamp; }
    // 查询版本戳；未监视返回 0。
    std::uint64_t stamp(std::string_view path) const {
        auto it = stamps_.find(std::string(path));
        return it == stamps_.end() ? 0 : it->second;
    }
    // 是否监视中。
    bool watching(std::string_view path) const { return stamps_.count(std::string(path)) != 0; }
private:
    std::unordered_map<std::string, std::uint64_t> stamps_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_FILE_WATCH_HPP
