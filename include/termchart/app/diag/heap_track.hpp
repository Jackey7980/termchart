// @concept C-12 —— 本文件落地：堆分配跟踪（记录分配与释放次数）
// heap_track.hpp —— 堆分配跟踪
//   调用：HeapTrack::alloc()/free()/allocations()/deallocations()/live_bytes()（记录一次分配）；记录一次释放。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_HEAP_TRACK_HPP
#define TERMCHART_APP_DIAG_HEAP_TRACK_HPP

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

// 堆分配跟踪：净分配计数。
class HeapTrack {
public:
    // 记录一次分配。
    void alloc(std::size_t bytes) noexcept { ++allocs_; live_ += bytes; }
    // 记录一次释放。
    void free(std::size_t bytes) noexcept { ++frees_; if (live_ >= bytes) live_ -= bytes; }
    // 分配次数。
    std::size_t allocations() const noexcept { return allocs_; }
    // 释放次数。
    std::size_t deallocations() const noexcept { return frees_; }
    // 当前存活字节。
    std::size_t live_bytes() const noexcept { return live_; }
private:
    std::size_t allocs_ = 0, frees_ = 0, live_ = 0;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_HEAP_TRACK_HPP
