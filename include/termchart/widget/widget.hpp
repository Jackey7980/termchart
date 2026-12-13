// @concept C-03 C-04 C-09 C-12
// widget.hpp —— widget 模块主头：保留式控件基类 + 主题色板值类型
//
// 模块定位（结构.md 二十二，层号 L18 见 TermchartModules.cmake）：
//   * Widget 是控件树的最小基类：身份（id / node handle）+ 几何（**亚格** bounds）
//     + 焦点（结构态 + 视觉态两组三态）+ 契约字段（tabindex / containment /
//     overflow_visible / role）+ 可覆写的命中测试与三段式路径。
//     它**不定义事件系统**——事件路由归 interaction/，无状态组件见
//     immediate_widget.hpp（即时模式），响应式值见 reactive.hpp。
//   * ThemePalette 是值语义色板：定义在 **color/（L2）**，因为它要同时驱动
//     控件（widget=L18）与图表（chart=L12）——留在 widget/ 里 chart 引用不到
//     （层号规则：只能 include 层号 ≤ 自己的文件），"全局主题"就分裂成两套。
//     这里保留 `termchart::widget::ThemePalette` 别名，既有写法一字不改。
//
// S0 的六项破坏性改动（一次做完，见 ROADMAP 修订记录）：
//   1. `focusable_` 默认 **false**——只有交互控件显式开；
//   2. `focused_`（bool）→ `FocusState` + `FocusVisual` 两组三态；
//   3. `bounds_`（格）→ `SubRect`（1/64 格定点），对外两个投影：
//      `bounds_cells()`（整格包围盒，布局/命中显示用）与 `bounds_sub()`（亚格）；
//   4. 新增 `path_to()`——三段式事件路由的路径来源，仍由 widget 层生成；
//   5. 新增 `tabindex_` / `containment_` / `overflow_visible_` 三个契约字段；
//   6. `on_event` 保持虚 + 默认 `return false`，`on_bubble` 保持 `void`。
#ifndef TERMCHART_WIDGET_WIDGET_HPP
#define TERMCHART_WIDGET_WIDGET_HPP

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "termchart/color/theme_palette.hpp"
#include "termchart/core/node_handle.hpp"
#include "termchart/core/point.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/core/rgb.hpp"
#include "termchart/core/style.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/export.hpp"
#include "termchart/interaction/route.hpp"
#include "termchart/widget/containment.hpp"
#include "termchart/widget/focus_order.hpp"
#include "termchart/widget/focus_visual.hpp"
#include "termchart/widget/invalidation.hpp"
#include "termchart/widget/role.hpp"

namespace termchart::widget {

// 色板定义在 color/（L2，图表与控件共用一份）；此处转发别名保持既有 API。
using termchart::color::ThemePalette;

// 便捷 Style 构造。保持 constexpr：主题表 + 这两个函数可在编译期拼出常量样式。
[[nodiscard]] constexpr Style style_fg(Rgb fg) noexcept {
    Style s{};
    s.set_fg(Color::rgb(fg));
    return s;
}
[[nodiscard]] constexpr Style style_fg_bg(Rgb fg, Rgb bg) noexcept {
    Style s{};
    s.set_fg(Color::rgb(fg));
    s.set_bg(Color::rgb(bg));
    return s;
}

// 控件基类。以身份参与控件树与命中测试：禁止拷贝/移动（父子指针与
// 焦点链都按地址走）。几何与 interaction::immediate 的坐标约定一致——
// 本层不做"格坐标 → 数据坐标"换算，鼠标格坐标原样进入 hit_test。
class Widget : public interaction::RouteNode {
public:
    explicit Widget(std::string id, Role role = Role::None);
    virtual ~Widget();

    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;
    Widget(Widget&&) = delete;
    Widget& operator=(Widget&&) = delete;

    [[nodiscard]] const std::string& id() const noexcept;

    // 节点句柄（64 位代际）。控件树/焦点链/命中表/路由路径**只持句柄**，
    // 不持裸指针；句柄由控件树分配（arena），叶子自己不解码 index。
    [[nodiscard]] NodeHandle handle() const noexcept;
    // 由容器在挂载时写入（index 从 1 起，0 表示尚未挂载）。
    void set_handle(NodeHandle handle) noexcept;

    // ---- 几何：亚格是权威表示 -------------------------------------------
    // `bounds_sub()` 返回 1/64 格定点矩形，是布局/命中/脏区的真值。
    // `bounds_cells()` 是"整格包围盒"投影（左上向下、右下向上取整），
    // 命中测试与"这块占哪几格"的判断都该用它，二者在整数格上完全一致。
    // `bounds()` 是 `bounds_cells()` 的兼容别名，既有代码不用改。
    [[nodiscard]] SubRect bounds_sub() const noexcept;
    [[nodiscard]] Rect bounds_cells() const noexcept;
    [[nodiscard]] Rect bounds() const noexcept;

    // 设置几何：浮点格入口（既有调用方）与亚格入口（布局内部）。
    // 亚格级移动**不触发** on_resize（整格投影没变就不必重排布局），
    // 只 bump paint；整格投影变化才回调 on_resize。
    void set_bounds(Rect bounds) noexcept;
    void set_bounds_sub(SubRect bounds) noexcept;

    [[nodiscard]] bool visible() const noexcept;
    void set_visible(bool on) noexcept;
    [[nodiscard]] bool enabled() const noexcept;
    void set_enabled(bool on) noexcept;

    // ---- 焦点 -----------------------------------------------------------
    // **默认不可聚焦**：容器、面板、装饰件不该各占一个 Tab 站。
    // 交互控件（button / text_area / select / tree / data_table …）在构造里
    // 显式 `set_focusable(true)`，并必须在 catalog 契约卡写明"为何可聚焦"。
    [[nodiscard]] bool focusable() const noexcept;
    void set_focusable(bool on) noexcept;

    // 结构态：自己/子树/无。容器在子件聚焦时应显示 `Within`（:focus-within）。
    [[nodiscard]] FocusState focus_state() const noexcept;
    void set_focus_state(FocusState state) noexcept;

    // 视觉态：画不画环、为什么画。由输入方式决定，组件不许自己判断。
    [[nodiscard]] FocusVisual focus_visual() const noexcept;
    void set_focus_visual(FocusVisual visual) noexcept;

    // 便捷：是否处于"自己持有焦点"。等价于 focus_state() == Self。
    [[nodiscard]] bool focused() const noexcept;
    // 便捷：`set_focus(true)` = Self + Programmatic（鼠标/程序聚焦，默认不画环）。
    // 键盘导航路径应改用 `focus_by_keyboard()`，它给 Visible。
    void set_focus(bool on) noexcept;
    void focus_by_keyboard(bool on) noexcept;
    // 子树是否含焦点（容器用；叶子恒等于 focused()）。
    [[nodiscard]] bool focus_within() const noexcept;

    // ---- Tab 顺序 --------------------------------------------------------
    // 收集本子树的可聚焦候选（深度优先、树序）。Widget 默认只收自己；
    // Container 覆写为"自己 + 递归子件"。真正的排序在 focus_order.hpp 里做，
    // 收集与排序分开，才能让 tree/data_table 的 roving tabindex 复用同一算法。
    virtual void collect_tab_stops(std::vector<TabStop>& out) const;
    [[nodiscard]] std::vector<TabStop> tab_stops() const;

    // ---- 契约字段 -------------------------------------------------------
    // Tab 顺序：0 = 按树序；>0 = 前置且升序；<0 = 不进 Tab 顺序（仍可程序聚焦）。
    [[nodiscard]] std::int32_t tabindex() const noexcept;
    void set_tabindex(std::int32_t index) noexcept;

    // containment 三档位掩码：告诉父级"这棵子树在哪些维度可跳过"。
    [[nodiscard]] Contain containment() const noexcept;
    void set_containment(Contain contain) noexcept;

    // 绘制是否允许溢出自身盒（白名单，默认 false）。
    [[nodiscard]] bool overflow_visible() const noexcept;
    void set_overflow_visible(bool on) noexcept;

    [[nodiscard]] Role role() const noexcept;
    void set_role(Role role) noexcept;
    [[nodiscard]] LabelSource label_source() const noexcept;
    void set_label_source(LabelSource source) noexcept;

    // ---- 三段式路由路径 --------------------------------------------------
    // 返回 根 → target 的节点链（根在前、目标在后）；找不到返回空。
    // 由 widget 层生成，interaction 层不遍历树（守住 L15 不依赖 L18）。
    // 基类默认：target 就是自己时返回 {this}；否则空。容器覆写为真正下钻。
    //
    // 两个入口分工：`path_to_nodes` 是类型安全的实现点（虚函数，容器覆写它），
    // `path_to` 只是喂给 `interaction::dispatch_two_phase` 的转换壳——
    // 这样连焦点编排都不必 dynamic_cast（-fno-rtti 构建也能过）。
    [[nodiscard]] virtual std::vector<Widget*> path_to_nodes(NodeHandle target) const;
    [[nodiscard]] std::vector<interaction::RouteNode*> path_to(NodeHandle target) const;

    // ---- 失效版本号 -----------------------------------------------------
    [[nodiscard]] const Invalidation& invalidation() const noexcept;
    void touch_paint() noexcept;
    void touch_measure() noexcept;
    void touch_structure() noexcept;

    // 命中测试：默认 = visible && enabled && bounds_sub.contains(p)。
    // **命中不 snap**：框边那半格必须归自己，否则会穿透到隔壁。
    // 子类可覆写（圆形按钮、镂空区、整树代理转发等）；覆写者自行决定
    // 是否沿用旗标判定。
    [[nodiscard]] virtual bool hit_test(Point p) const noexcept;

    // 整树重排钩子：默认空实现（叶子控件无需重排）。容器覆写为"先排自己、
    // 再递归子容器"，从而一次 relayout() 拍平整棵控件树。Widget 基类不定义
    // layout（那是容器的事），所以这里只提供安全的递归落点。
    virtual void relayout() noexcept {}

    // 生命周期钩子（Textual on_mount/on_unmount/on_resize 的 C++ 翻译）。
    // 默认空实现；set_bounds 在**整格投影**实际变化时调用 on_resize。
    virtual void on_mount() noexcept {}
    virtual void on_unmount() noexcept {}
    virtual void on_resize(Rect old_bounds, Rect new_bounds) noexcept {
        (void)old_bounds;
        (void)new_bounds;
    }

    // RouteNode 的默认落点：不捕获、不处理、继续冒泡。子类按需覆写。
    bool on_event(const interaction::Event&) noexcept override { return false; }

private:
    std::string id_;
    NodeHandle handle_{};
    SubRect bounds_{};  // 1/64 格定点：布局/命中的权威表示
    std::uint32_t version_ = 1;
    bool visible_ = true;
    bool enabled_ = true;
    bool focusable_ = false;  // S0.3：默认不可聚焦
    bool overflow_visible_ = false;
    FocusState focus_state_ = FocusState::None;
    FocusVisual focus_visual_ = FocusVisual::None;
    std::int32_t tabindex_ = 0;
    Contain containment_ = Contain::None;
    Role role_ = Role::None;
    LabelSource label_source_ = LabelSource::None;
    Invalidation invalidation_{};
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_WIDGET_HPP
