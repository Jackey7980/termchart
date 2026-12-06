#include "termchart/app/test_pilot.hpp"

#include <utility>

namespace termchart::app {

void Pilot::press(char32_t ch, interaction::ModMask mods) noexcept {
    post(interaction::Event{interaction::KeyEvent{interaction::Key::Char, ch, mods}});
}

void Pilot::post(interaction::Event event) noexcept {
    interaction::Dispatcher* const dispatcher = dispatcher_;
    queue_.post([event = std::move(event), dispatcher]() {
        if (dispatcher) {
            dispatcher->dispatch(event);
        }
    });
    ++pending_;
}

void Pilot::post_task(PostQueue::Task task) noexcept {
    queue_.post(std::move(task));
    ++pending_;
}

std::uint64_t Pilot::await_idle(std::uint64_t max_frames) {
    std::uint64_t frames = 0;
    int idle_frames = 0;
    while (frames < max_frames && idle_frames < 2) {
        loop_.run(1);
        ++frames;
        const std::size_t done = queue_.drain();
        pending_ = done >= pending_ ? 0 : pending_ - done;
        idle_frames = done == 0 && pending_ == 0 ? idle_frames + 1 : 0;
    }
    return frames;
}

}  // namespace termchart::app
