#include "termchart/widget/screen.hpp"

namespace termchart::widget {

Screen::Screen(std::string id) : Widget(std::move(id)) {}
Screen::~Screen() = default;

bool Screen::handle_event(const interaction::Event&) noexcept { return false; }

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
