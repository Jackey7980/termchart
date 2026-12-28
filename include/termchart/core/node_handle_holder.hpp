// @concept C-02 C-08
// node_handle_holder.hpp —— 低层组件的句柄/瞬态零开销底座（无虚表、无额外状态）
//
// 只负责运行时生命周期两件事，不做任何身份声明：
//   * 句柄：按值持有 64 位代际句柄 NodeHandle（index + version，禁裸指针、不降级为
//     普通整数），handle() 按值返回；跨帧只许持句柄。
//   * 瞬态：reset_transient() 默认空操作，给无跨帧可变状态的低层组件用。
//     组件一旦持有跨帧可变状态，必须自己声明同名 reset_transient() 真清理，
//     不允许靠本底座空实现把真重置吞掉（tools/tests/test_identity_components.py 守住）。
#ifndef TERMCHART_CORE_NODE_HANDLE_HOLDER_HPP
#define TERMCHART_CORE_NODE_HANDLE_HOLDER_HPP

#include "termchart/core/node_handle.hpp"

namespace termchart::core {

template <class Derived>
// CRTP 句柄底座：Derived 只用于类型区分，不要求任何成员；无虚函数、无额外内存。
class NodeHandleHolder {
public:
    // 用节点句柄构造。
    explicit constexpr NodeHandleHolder(::termchart::NodeHandle handle) noexcept
        : handle_(handle) {}
    // 节点句柄（64 位代际句柄，按值返回，绝不借出裸指针）。
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }
    // 复位瞬态（默认空操作：无状态组件的语义；有状态组件必须自行声明真清理）。
    void reset_transient() noexcept {}

private:
    ::termchart::NodeHandle handle_;
};

}  // namespace termchart::core

#endif  // TERMCHART_CORE_NODE_HANDLE_HOLDER_HPP
