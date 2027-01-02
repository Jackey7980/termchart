// @concept C-11 —— 本文件落地：冲突解决策略（按策略选择本地或远端版本）
// conflict_resolve.hpp —— 冲突解决策略
//   调用：ConflictResolve::ConflictResolve()/resolve()（用策略构造）；解决本地与远端的冲突。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_CONFLICT_RESOLVE_HPP
#define TERMCHART_APP_DOC_CONFLICT_RESOLVE_HPP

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

// 冲突策略：取本地、取远端、标记冲突。
enum class ConflictPolicy : std::uint8_t { UseLocal, UseRemote, MarkConflict };

// 冲突解决：按策略返回选定文本。
class ConflictResolve {
public:
    // 用策略构造。
    explicit ConflictResolve(ConflictPolicy policy) noexcept : policy_(policy) {}
    // 解决本地与远端的冲突。
    std::string resolve(std::string_view local, std::string_view remote) const {
        if (policy_ == ConflictPolicy::UseLocal) return std::string(local);
        if (policy_ == ConflictPolicy::UseRemote) return std::string(remote);
        std::string out{"<<<<<<< local\n"};
        out.append(local).append("\n=======\n").append(remote).append("\n>>>>>>> remote\n");
        return out;
    }
private:
    ConflictPolicy policy_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_CONFLICT_RESOLVE_HPP
