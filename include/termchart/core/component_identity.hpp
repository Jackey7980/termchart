// @concept C-01 C-02 C-03 C-06 C-07 C-08 C-09 C-10 C-11 C-12
// component_identity.hpp —— 低层组件的纯编译期身份底座：零状态、零虚表、零额外内存
//
// 只声明「我是谁」四个静态身份函数：registered_name / concept_tag / tier / role。
// 身份值只从派生类的静态常量读，不持任何数据成员，不参与运行时对象布局。
// 句柄与瞬态复位不在这里，由 node_handle_holder.hpp 单独管理（两类不混）。
#ifndef TERMCHART_CORE_COMPONENT_IDENTITY_HPP
#define TERMCHART_CORE_COMPONENT_IDENTITY_HPP

namespace termchart::core {

template <class Derived>
// CRTP 纯身份底座，零状态零虚表：转发四个身份函数，Derived 提供静态
// kName / kConcept / kTier / kRole。故意不写成声明宏：类声明保持显式，
// 源码文本解析型工具（gen_api_docs.py）与 Doxygen/IDE 才能看见每个组件类。
struct ComponentIdentity {
    // 稳定注册名。
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return Derived::kName; }
    // 概念标记。
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return Derived::kConcept; }
    // 契约档位。
    [[nodiscard]] static constexpr char tier() noexcept { return Derived::kTier; }
    // 语义角色名。
    [[nodiscard]] static constexpr const char* role() noexcept { return Derived::kRole; }
};

}  // namespace termchart::core

#endif  // TERMCHART_CORE_COMPONENT_IDENTITY_HPP
