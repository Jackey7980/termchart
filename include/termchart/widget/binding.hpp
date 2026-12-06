// binding.hpp —— 显式数据绑定（Textual reactive/watch 的 C++ 翻译）
//
// C++ 没有反射/命名约定（watch_<name>），因此绑定必须是显式调用：
//   auto sub = bind(observable, [&w](int v) { w.set_value(v); });
// 双向绑定把两个 Observable 互相订阅；Observable 自带的"值未变不通知"
// 与重入挂起机制保证不会无限回环。
#ifndef TERMCHART_WIDGET_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_HPP

#include <utility>

#include "termchart/export.hpp"
#include "termchart/widget/reactive.hpp"

namespace termchart::widget {

// vtable 锚点：所有 binding 的公共基类，析构定义落在 src/widget/binding.cpp。
class BindingBase {
public:
    virtual ~BindingBase();
    BindingBase() = default;
    BindingBase(const BindingBase&) = delete;
    BindingBase& operator=(const BindingBase&) = delete;
};

// 单向绑定：source 变化时调用 setter。返回的 Subscription 析构即解绑。
template <typename T, typename Setter>
[[nodiscard]] Subscription bind(Observable<T>& source, Setter setter) {
    return source.subscribe([setter = std::move(setter)](const T& value, const T&) {
        setter(value);
    });
}

struct TwoWayBinding {
    Subscription a_to_b;
    Subscription b_to_a;
};

// 双向绑定：任一侧 set() 都会同步另一侧；两侧初值以 a 为准立即对齐。
template <typename T>
[[nodiscard]] TwoWayBinding bind_two_way(Observable<T>& a, Observable<T>& b) {
    TwoWayBinding result;
    result.a_to_b = bind(a, [&b](const T& value) { b.set(value); });
    result.b_to_a = bind(b, [&a](const T& value) { a.set(value); });
    if (a.get() != b.get()) {
        b.set(a.get());
    }
    return result;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BINDING_HPP
