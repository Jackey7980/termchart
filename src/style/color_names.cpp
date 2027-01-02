// style/color_names.cpp —— find_color 实现（见 style/color_names.hpp）
#include "termchart/style/color_names.hpp"

#include <cstring>

namespace termchart::style {

const ColorName* find_color(std::string_view name) noexcept {
    for (const ColorName& entry : kColorNames) {
        if (entry.name.size() == name.size() && 0 == std::memcmp(entry.name.data(), name.data(), name.size())) {
            return &entry;
        }
    }
    return nullptr;
}

}  // namespace termchart::style
