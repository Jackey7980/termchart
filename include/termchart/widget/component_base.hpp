// @concept C-02 C-11 C-12
// component_base.hpp —— 组件公共基类：所有转发函数只写一次，业务组件零重复函数
//
// 业务组件继承 ComponentBase<Beh>（CRTP），只需声明：
//   * kName：注册名（静态字符串）
//   * kRole / kLabel / kTier：契约三要素
//   * 构造函数：把 Behavior 实例交给基类
// build / measure / handle / registered_name / default_contract / on_key /
// state_version / reset_transient / set_text / set_value / set_selected 全部
// 在基类实现一次，209 个组件不再各自抄一遍。
// 数学（显示宽度、缩放、布局累加）一律在 Behavior 与底层算法模块，不进业务头。
#ifndef TERMCHART_WIDGET_COMPONENT_BASE_HPP
#define TERMCHART_WIDGET_COMPONENT_BASE_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

#include "termchart/core/node_handle.hpp"
#include "termchart/layout/core/constraints.hpp"
#include "termchart/widget/behavior.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::widget {

// 由契约三要素构造标准契约卡（唯一工厂，业务头不重复赋值字段）。
[[nodiscard]] inline WidgetContract make_contract(char tier, Role role,
                                                 LabelSource label) noexcept {
    WidgetContract c;
    c.tier = tier;
    c.containment = "measure,hit,paint";
    c.role = role;
    c.label_source = label;
    c.has_measure = true;
    c.has_hit = true;
    return c;
}

// CRTP 基类：Derived 提供静态 kName / kRole / kLabel / kTier 与构造 Behav 的构造体。
template <class Derived, class Beh>
class ComponentBase {
public:
    explicit ComponentBase(NodeHandle h)
        : behavior_(h, Derived::kName, Derived::kRole) {
        behavior_.set_label_source(Derived::kLabel);
        if constexpr (requires { Derived::configure(behavior_); }) {
            Derived::configure(behavior_);
        }
    }

    // ---- 全部公共转发：只在此处实现一次 ------------------------------------
    void build(const BuildContext& ctx, Node& out) { behavior_.build(ctx, out); }
    [[nodiscard]] Size measure(const Constraints& c) const { return behavior_.measure(c); }
    [[nodiscard]] NodeHandle handle() const noexcept { return behavior_.handle(); }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return Derived::kName; }
    [[nodiscard]] static WidgetContract default_contract() noexcept {
        return make_contract(Derived::kTier, Derived::kRole, Derived::kLabel);
    }
    [[nodiscard]] KeyAction on_key(const interaction::KeyEvent& e) noexcept {
        return behavior_.on_key(e);
    }
    [[nodiscard]] std::uint32_t state_version() const noexcept { return behavior_.state_version(); }
    void reset_transient() noexcept { behavior_.reset_transient(); }
    void set_text(std::string_view t) { behavior_.set_text(t); }
    void set_value(double v) noexcept { behavior_.set_value(v); }
    [[nodiscard]] double value() const noexcept { return behavior_.value(); }
    void set_range(double lo, double hi, double step = 1) noexcept { behavior_.set_range(lo, hi, step); }
    void set_selected(std::size_t i) noexcept { behavior_.set_selected(i); }
    void set_extent(std::size_t rows, std::size_t cols) noexcept { behavior_.set_extent(rows, cols); }
    void set_scroll(std::size_t top) noexcept { behavior_.set_scroll(top); }
    // 需做行为专属配置（如 set_track_cells / set_viewport / set_layout）时取底层行为。
    [[nodiscard]] Beh& behavior() noexcept { return behavior_; }
    [[nodiscard]] const Beh& behavior() const noexcept { return behavior_; }

protected:
    Beh behavior_;
};

}  // namespace termchart::widget

// 组件声明宏：所有函数已在 ComponentBase 实现一次，这里只展开身份常量与构造。
// 业务组件文件只需手写一行身份（类名/注册名/角色/标签来源/档位/行为类型）。
#define TERMCHART_WIDGET_COMPONENT(Cls, Name, RoleEnum, LabelEnum, TierChar, Beh)               \
    class Cls final                                                                             \
        : public ::termchart::widget::ComponentBase<Cls, ::termchart::widget::Beh> {            \
    public:                                                                                     \
        static constexpr const char* kName = Name;                                              \
        static constexpr ::termchart::widget::Role kRole = ::termchart::widget::Role::RoleEnum; \
        static constexpr ::termchart::widget::LabelSource kLabel =                              \
            ::termchart::widget::LabelSource::LabelEnum;                                        \
        static constexpr char kTier = TierChar;                                                 \
        explicit Cls(::termchart::NodeHandle h) : ComponentBase(h) {}                           \
    };

#endif  // TERMCHART_WIDGET_COMPONENT_BASE_HPP
