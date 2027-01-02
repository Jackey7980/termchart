// @concept C-11 —— 本文件落地：自动保存状态（记录脏标记与上次保存时刻）
// autosave.hpp —— 自动保存状态
//   调用：Autosave::touch()/saved()/dirty()/last_save()（标记内容已修改）；记录一次保存；清除脏标记。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_AUTOSAVE_HPP
#define TERMCHART_APP_DOC_AUTOSAVE_HPP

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

// 自动保存状态：跟踪是否需要保存与上次保存时间。
class Autosave {
public:
    // 标记内容已修改。
    void touch() noexcept { dirty_ = true; }
    // 记录一次保存；清除脏标记。
    void saved(double now) noexcept { dirty_ = false; last_save_ = now; }
    // 是否需要保存。
    bool dirty() const noexcept { return dirty_; }
    // 上次保存时刻；从未保存为 0。
    double last_save() const noexcept { return last_save_; }
private:
    bool dirty_ = false;
    double last_save_ = 0.0;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_AUTOSAVE_HPP
