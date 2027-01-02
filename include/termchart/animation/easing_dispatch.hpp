// animation/easing_dispatch.hpp —— 缓动统一入口（§14.1"组合层"）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：animation/ 只做
// 组合，不写数学——所有曲线求值都在 math/（63 条内置 + bezier.hpp 的 8 类
// 参数化），本文件只做 variant 分发与 **[0,1] 输出钳位**（§6.2 输出口径）。
//
// EasingFn 的 9 类成员 = math::Easing（63 条）+ 8 类参数化（§6.3）。
// `Easing` → `EasingFn` 隐式构造天然成立（variant），chart::AnimationTrack
// 的 easing 字段换成 EasingFn 后旧调用点不需要改（§10 接口点 2）。
#ifndef TERMCHART_ANIMATION_EASING_DISPATCH_HPP
#define TERMCHART_ANIMATION_EASING_DISPATCH_HPP

#include <variant>

#include "termchart/math/scalar/bezier.hpp"
#include "termchart/math/scalar/easing.hpp"

namespace termchart::animation {

// §6.3：63 条内置 + 8 类参数化的统一缓动类型。
using EasingFn = std::variant<math::Easing,          // 63 条内置
                              math::CubicBezier,     // css cubic-bezier
                              math::Steps,           // css steps(n, jump)
                              math::Spring,          // 三支解析解
                              math::Keyframe,        // 时间-值控制点
                              math::Power,           // t^n 运行时变档
                              math::Damped,          // 阻尼振荡尾巴
                              math::Ramp,            // 两端驻留
                              math::TableEasing>;    // 外部采样表

// 统一求值：**恒 ∈ [0,1]**（钳位契约在这里，曲线本体可越界）。
// 非有限 t → 0；variant 各分支的求值全部来自 math/（§4.2"组合层不写数学"）。
[[nodiscard]] double apply_easing(const EasingFn& fn, double t) noexcept;

}  // namespace termchart::animation

#endif  // TERMCHART_ANIMATION_EASING_DISPATCH_HPP
