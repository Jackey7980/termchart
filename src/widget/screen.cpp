#include "termchart/widget/screen.hpp"

namespace termchart::widget {

Screen::Screen(std::string id) : Container(std::move(id)) {}
Screen::~Screen() = default;

bool Screen::handle_event(const interaction::Event&) noexcept { return false; }

void Screen::focus_node(NodeHandle target, bool keyboard) noexcept {
    // 旧链：全部退回 None。用 path_to 重算而不是"记住上一次是谁"，
    // 因为树结构可能在两次聚焦之间变了（这正是句柄带代际的意义）。
    const std::vector<Widget*> old_path = path_to_nodes(focus_.current());
    for (Widget* w : old_path) {
        if (w && w != this) {
            w->set_focus_state(FocusState::None);
        }
    }

    if (!target.valid()) {
        focus_.clear();
        set_focus_state(FocusState::None);
        return;
    }

    const std::vector<Widget*> path = path_to_nodes(target);
    if (path.empty()) {
        // 目标不在树里（被删 / 句柄过期）：焦点落空，而不是"静默保留旧焦点"。
        focus_.clear();
        set_focus_state(FocusState::None);
        return;
    }

    focus_.set(target);
    for (std::size_t i = 0; i < path.size(); ++i) {
        Widget* w = path[i];
        if (!w) {
            continue;
        }
        const bool is_target = (i + 1 == path.size());
        if (is_target) {
            w->set_focus_state(FocusState::Self);
            w->set_focus_visual(focus_visual_for(FocusState::Self, keyboard));
        } else {
            w->set_focus_state(FocusState::Within);
            // 祖先不画自己的环（Within 的环由样式表按 :focus-within 决定）。
            w->set_focus_visual(FocusVisual::None);
        }
    }
}

NodeHandle Screen::focused_node() const noexcept { return focus_.current(); }

bool Screen::focus_next() noexcept {
    const std::vector<TabStop> ordered = order_tab_stops(tab_stops());
    if (ordered.empty()) {
        return false;
    }
    const NodeHandle next = next_tab_stop(ordered, focus_.current());
    focus_node(next, /*keyboard=*/true);
    return next.valid();
}

bool Screen::focus_prev() noexcept {
    const std::vector<TabStop> ordered = order_tab_stops(tab_stops());
    if (ordered.empty()) {
        return false;
    }
    const NodeHandle prev = prev_tab_stop(ordered, focus_.current());
    focus_node(prev, /*keyboard=*/true);
    return prev.valid();
}

ScreenStack::~ScreenStack() {
    while (!screens_.empty()) {
        [[maybe_unused]] std::unique_ptr<Screen> ignored = pop();
    }
}

void ScreenStack::push(std::unique_ptr<Screen> screen) {
    if (!screen) {
        return;
    }
    screens_.push_back(std::move(screen));
    screens_.back()->on_mount();
}

std::unique_ptr<Screen> ScreenStack::pop() {
    if (screens_.empty()) {
        return nullptr;
    }
    std::unique_ptr<Screen> top = std::move(screens_.back());
    screens_.pop_back();
    top->on_unmount();
    return top;
}

Screen* ScreenStack::top() noexcept { return screens_.empty() ? nullptr : screens_.back().get(); }

const Screen* ScreenStack::top() const noexcept {
    return screens_.empty() ? nullptr : screens_.back().get();
}

void ScreenStack::render_all(canvas::Canvas& canvas, const ThemePalette& theme) {
    for (auto& screen : screens_) {
        if (screen->visible()) {
            screen->render(canvas, theme);
        }
    }
}

bool ScreenStack::dispatch(const interaction::Event& event) noexcept {
    for (auto it = screens_.rbegin(); it != screens_.rend(); ++it) {
        Screen* screen = it->get();
        if (!screen || !screen->visible() || !screen->enabled()) {
            continue;
        }
        const bool consumed = screen->handle_event(event);
        if (consumed || screen->modal()) {
            return consumed;
        }
    }
    return false;
}

}  // namespace termchart::widget
