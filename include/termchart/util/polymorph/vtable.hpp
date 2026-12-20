// @concept C-07
// vtable.hpp.hpp —— 手写虚表
// 手工填实：构造/析构/调用三个函数指针。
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

namespace termchart::kit::util::polymorph {

// 手写虚表：构造、析构、调用三个槽位。
struct VTable {
    void* (*create)() = nullptr;        // 构造
    void (*destroy)(void*) = nullptr;   // 析构
    int (*invoke)(void*, int) = nullptr; // 调用
};

}  // namespace termchart::kit::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_VTABLE_HPP
