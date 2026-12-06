#include "termchart/interaction/selection.hpp"

#include <algorithm>

#include "termchart/util/utf8.hpp"

namespace termchart::interaction {

bool TextSelection::empty() const noexcept {
    return !active || (x0 == x1 && y0 == y1);
}

std::uint32_t TextSelection::left() const noexcept { return std::min(x0, x1); }
std::uint32_t TextSelection::right() const noexcept { return std::max(x0, x1); }
std::uint32_t TextSelection::top() const noexcept { return std::min(y0, y1); }
std::uint32_t TextSelection::bottom() const noexcept { return std::max(y0, y1); }

bool TextSelection::contains(std::uint32_t x, std::uint32_t y) const noexcept {
    return active && x >= left() && x <= right() && y >= top() && y <= bottom();
}

void begin_selection(TextSelection& selection, Point at) noexcept {
    selection.x0 = selection.x1 = static_cast<std::uint32_t>(at.x < 0.0 ? 0.0 : at.x);
    selection.y0 = selection.y1 = static_cast<std::uint32_t>(at.y < 0.0 ? 0.0 : at.y);
    selection.active = true;
}

void update_selection(TextSelection& selection, Point at) noexcept {
    if (!selection.active) {
        return;
    }
    selection.x1 = static_cast<std::uint32_t>(at.x < 0.0 ? 0.0 : at.x);
    selection.y1 = static_cast<std::uint32_t>(at.y < 0.0 ? 0.0 : at.y);
}

void end_selection(TextSelection& selection) noexcept { selection.active = false; }

std::string extract_text(const canvas::Canvas& canvas, const TextSelection& selection) {
    if (selection.empty() || canvas.width() == 0 || canvas.height() == 0) {
        return {};
    }
    const std::uint32_t x1 = std::min(selection.right(), canvas.width() - 1);
    const std::uint32_t y1 = std::min(selection.bottom(), canvas.height() - 1);
    const std::uint32_t x0 = std::min(selection.left(), x1);
    const std::uint32_t y0 = std::min(selection.top(), y1);
    std::string out;
    for (std::uint32_t y = y0; y <= y1; ++y) {
        for (std::uint32_t x = x0; x <= x1; ++x) {
            const char32_t cp = canvas.at(x, y).cp;
            if (cp != U'\0') {
                util::append(out, cp);
            }
        }
        if (y != y1) {
            out.push_back('\n');
        }
    }
    return out;
}

std::string copy_selection(const canvas::Canvas& canvas, const TextSelection& selection,
                           term::ClipboardTarget target) {
    const std::string text = extract_text(canvas, selection);
    if (text.empty()) {
        return {};
    }
    return term::clipboard_set(text, target);
}

}  // namespace termchart::interaction
