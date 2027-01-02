// @concept C-12 —— 本文件落地：内存快照（记录某时刻的堆栈用量）
// memory_snapshot.hpp —— 内存快照
//   调用：MemorySnapshot::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_MEMORY_SNAPSHOT_HPP
#define TERMCHART_APP_DIAG_MEMORY_SNAPSHOT_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 内存快照：某时刻的用量数值。
struct MemorySnapshot {
    std::size_t heap_bytes = 0;   // 堆用量
    std::size_t stack_bytes = 0;  // 栈用量
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_MEMORY_SNAPSHOT_HPP
