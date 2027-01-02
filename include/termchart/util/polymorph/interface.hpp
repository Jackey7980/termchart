// @concept C-07 —— 本文件落地：接口擦除槽（保存类型 id 与函数指针）
// interface.hpp —— 接口擦除槽
//   调用：Interface::公开符号见正文。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_INTERFACE_HPP
#define TERMCHART_UTIL_POLYMORPH_INTERFACE_HPP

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

// 接口擦除槽：类型 id 与函数指针。
struct Interface {
    const void* type_id = nullptr;  // 类型标识
    void* (*fn)(void*) = nullptr;   // 擦除后的函数指针
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_INTERFACE_HPP
