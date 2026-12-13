#include "termchart/widget/widget.hpp"

#include <utility>

namespace termchart::widget {

Widget::Widget(std::string id, Role role)
    : id_(std::move(id)), role_(role) {}

Widget::~Widget() = default;

const std::string& Widget::id() const noexcept { return id_; }

NodeHandle Widget::handle() const noexcept { return handle_; }
void Widget::set_handle(NodeHandle handle) noexcept { handle_ = handle; }

// ---- 几何 -------------------------------------------------------------

SubRect Widget::bounds_sub() const noexcept { return bounds_; }

Rect Widget::bounds_cells() const noexcept { return bounds_.cells(); }

Rect Widget::bounds() const noexcept { return bounds_.cells(); }

void Widget::set_bounds(Rect bounds) noexcept {
    set_bounds_sub(SubRect::from_rect(bounds));
}

void Widget::set_bounds_sub(SubRect bounds) noexcept {
    if (bounds_ == bounds) {
        return;
    }
    const Rect old_cells = bounds_.cells();
    bounds_ = bounds;
    const Rect new_cells = bounds_.cells();
    // 亚格级移动不重排（整格投影一致时布局结论不变），只标记需要重画；
    // 整格投影变了才回调 on_resize——这是"改一处不变多处"的第一道闸。
    if (old_cells != new_cells) {
        invalidation_.bump_measure();
        on_resize(old_cells, new_cells);
        return;
    }
    invalidation_.bump_paint();
}

bool Widget::visible() const noexcept { return visible_; }
void Widget::set_visible(bool on) noexcept {
    if (visible_ == on) {
        return;
    }
    visible_ = on;
    invalidation_.bump_paint();
}

bool Widget::enabled() const noexcept { return enabled_; }
void Widget::set_enabled(bool on) noexcept {
    if (enabled_ == on) {
        return;
    }
    enabled_ = on;
    // 禁用会连带清焦点视觉（不可交互的控件不该画焦点环）。
    if (!on) {
        focus_state_ = FocusState::None;
        focus_visual_ = FocusVisual::None;
    }
    invalidation_.bump_paint();
}

// ---- 焦点 -------------------------------------------------------------

bool Widget::focusable() const noexcept { return focusable_; }
void Widget::set_focusable(bool on) noexcept {
    if (focusable_ == on) {
        return;
    }
    focusable_ = on;
    if (!on) {
        focus_state_ = FocusState::None;
        focus_visual_ = FocusVisual::None;
    }
    // 影响命中表 / 焦点链 / a11y 树。
    invalidation_.bump_structure();
}

FocusState Widget::focus_state() const noexcept { return focus_state_; }

void Widget::set_focus_state(FocusState state) noexcept {
    // `Self` 要求自身可聚焦（不可聚焦节点拿到 Self 是调用方 bug，直接忽略）；
    // `Within` **不**要求——祖先容器通常 focusable=false，却必须能表达
    // :focus-within，否则"焦点在子树里"这个结构事实就没地方存。
    if (state == FocusState::Self && !focusable_) {
        return;
    }
    if (focus_state_ == state) {
        return;
    }
    // 拿到焦点意味着"这一块要重画"，但布局没变。
    focus_state_ = state;
    if (state == FocusState::None) {
        focus_visual_ = FocusVisual::None;
    }
    invalidation_.bump_paint();
}

FocusVisual Widget::focus_visual() const noexcept { return focus_visual_; }

void Widget::set_focus_visual(FocusVisual visual) noexcept {
    if (focus_visual_ == visual) {
        return;
    }
    focus_visual_ = visual;
    invalidation_.bump_paint();
}

bool Widget::focused() const noexcept { return focus_state_ == FocusState::Self; }

void Widget::set_focus(bool on) noexcept {
    if (on) {
        // 不可见 / 禁用 / 不可聚焦的控件拒绝拿焦点：静默 no-op 而不是断言，
        // 因为调用方常见场景是"统一给一批控件设焦点"。
        if (!focusable_ || !enabled_ || !visible_) {
            return;
        }
        set_focus_state(FocusState::Self);
        set_focus_visual(focus_visual_for(FocusState::Self, /*keyboard=*/false));
        return;
    }
    set_focus_state(FocusState::None);
}

void Widget::focus_by_keyboard(bool on) noexcept {
    if (on) {
        if (!focusable_ || !enabled_ || !visible_) {
            return;
        }
        set_focus_state(FocusState::Self);
        set_focus_visual(focus_visual_for(FocusState::Self, /*keyboard=*/true));
        return;
    }
    set_focus_state(FocusState::None);
}

bool Widget::focus_within() const noexcept {
    return widget::focus_within(focus_state_);
}

// ---- 契约字段 ---------------------------------------------------------

std::int32_t Widget::tabindex() const noexcept { return tabindex_; }

void Widget::set_tabindex(std::int32_t index) noexcept {
    if (tabindex_ == index) {
        return;
    }
    tabindex_ = index;
    invalidation_.bump_structure();
}

Contain Widget::containment() const noexcept { return containment_; }
void Widget::set_containment(Contain contain) noexcept { containment_ = contain; }

bool Widget::overflow_visible() const noexcept { return overflow_visible_; }
void Widget::set_overflow_visible(bool on) noexcept {
    if (overflow_visible_ == on) {
        return;
    }
    overflow_visible_ = on;
    // 溢出白名单影响脏区扩张范围。
    invalidation_.bump_paint();
}

Role Widget::role() const noexcept { return role_; }
void Widget::set_role(Role role) noexcept {
    if (role_ == role) {
        return;
    }
    role_ = role;
    invalidation_.bump_structure();
}

LabelSource Widget::label_source() const noexcept { return label_source_; }
void Widget::set_label_source(LabelSource source) noexcept {
    if (label_source_ == source) {
        return;
    }
    label_source_ = source;
    invalidation_.bump_structure();
}

// ---- Tab 顺序 ---------------------------------------------------------

void Widget::collect_tab_stops(std::vector<TabStop>& out) const {
    // 默认只收自己：叶子控件没有子件。容器覆写为递归。
    TabStop stop;
    stop.handle = handle_;
    stop.tabindex = tabindex_;
    stop.focusable = focusable_;
    stop.visible = visible_;
    stop.enabled = enabled_;
    out.push_back(stop);
}

std::vector<TabStop> Widget::tab_stops() const {
    std::vector<TabStop> out;
    collect_tab_stops(out);
    return out;
}

// ---- 路由 -------------------------------------------------------------

std::vector<Widget*> Widget::path_to_nodes(NodeHandle target) const {
    // 叶子默认：只有目标是本节点自身时才给路径；容器覆写为真正下钻。
    if (target.valid() && target == handle_) {
        return {const_cast<Widget*>(this)};
    }
    return {};
}

std::vector<interaction::RouteNode*> Widget::path_to(NodeHandle target) const {
    const std::vector<Widget*> nodes = path_to_nodes(target);
    std::vector<interaction::RouteNode*> path;
    path.reserve(nodes.size());
    for (Widget* w : nodes) {
        path.push_back(static_cast<interaction::RouteNode*>(w));
    }
    return path;
}

// ---- 失效 -------------------------------------------------------------

const Invalidation& Widget::invalidation() const noexcept { return invalidation_; }
void Widget::touch_paint() noexcept { invalidation_.bump_paint(); }
void Widget::touch_measure() noexcept { invalidation_.bump_measure(); }
void Widget::touch_structure() noexcept { invalidation_.bump_structure(); }

// ---- 命中 -------------------------------------------------------------

bool Widget::hit_test(Point p) const noexcept {
    return visible_ && enabled_ && bounds_.contains(p);
}

}  // namespace termchart::widget
