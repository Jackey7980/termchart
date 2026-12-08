// font_set.cpp —— 字体链的覆盖解析
#include "termchart/font/font_set.hpp"

#include <utility>

namespace termchart::font {
namespace {

// 空链的 primary 引用目标：静态空字体，避免返回野引用。
const FontFace& empty_face() noexcept {
    static const FontFace face{};
    return face;
}

}  // namespace

void FontSet::set_primary(FontFace face) {
    if (!face.valid()) {
        return;
    }
    if (faces_.empty()) {
        faces_.push_back(std::move(face));
        return;
    }
    faces_.front() = std::move(face);
    // 主字体换掉后，原有后备里若有同一 identity 的项会重复，去掉它保持链干净。
    const std::uint64_t id = faces_.front().identity();
    for (std::size_t i = 1; i < faces_.size();) {
        if (faces_[i].identity() == id) {
            faces_.erase(faces_.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }
}

void FontSet::add_fallback(FontFace face) {
    if (!face.valid()) {
        return;
    }
    if (faces_.empty()) {
        faces_.push_back(std::move(face));
        return;
    }
    for (const auto& existing : faces_) {
        if (existing.identity() == face.identity()) {
            return;  // 同一字体不重复入链
        }
    }
    faces_.push_back(std::move(face));
}

bool FontSet::empty() const noexcept { return faces_.empty(); }

std::size_t FontSet::size() const noexcept { return faces_.size(); }

const FontFace& FontSet::at(std::size_t index) const noexcept {
    return index < faces_.size() ? faces_[index] : empty_face();
}

const FontFace& FontSet::primary() const noexcept {
    return faces_.empty() ? empty_face() : faces_.front();
}

const FontFace* FontSet::resolve(char32_t codepoint) const noexcept {
    for (const auto& face : faces_) {
        if (face.has_glyph(codepoint)) {
            return &face;
        }
    }
    return nullptr;
}

const FontFace* FontSet::resolve_or_primary(char32_t codepoint) const noexcept {
    if (const FontFace* hit = resolve(codepoint); hit != nullptr) {
        return hit;
    }
    return faces_.empty() ? nullptr : &faces_.front();
}

std::uint64_t FontSet::fingerprint() const noexcept {
    // FNV-1a / 64：稳定、廉价、冲突率对"字体链"这种低基数键足够。
    std::uint64_t hash = 1469598103934665603ull;
    for (const auto& face : faces_) {
        std::uint64_t v = face.identity();
        for (int shift = 0; shift < 64; shift += 8) {
            hash ^= (v >> shift) & 0xFFull;
            hash *= 1099511628211ull;
        }
    }
    return hash;
}

void FontSet::clear() noexcept { faces_.clear(); }

}  // namespace termchart::font
