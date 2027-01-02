// @concept C-07 —— 本文件落地：手写虚表（构造/析构/调用三个函数指针）
// vtable.hpp —— 手写虚表
//   调用：VTable::void()/int()。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_VTABLE_HPP
#define TERMCHART_UTIL_POLYMORPH_VTABLE_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::util::polymorph {

// 手写虚表：构造、析构、调用三个槽位。
struct VTable {
    void* (*create)() = nullptr;        // 构造
    void (*destroy)(void*) = nullptr;   // 析构
    int (*invoke)(void*, int) = nullptr; // 调用
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_VTABLE_HPP
