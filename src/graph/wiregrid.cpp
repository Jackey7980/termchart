// wiregrid.cpp —— 连线占位栅格实现
#include "termchart/graph/wiregrid.hpp"

#include <algorithm>
#include <cstddef>

namespace termchart::graph {

WireGrid::WireGrid(std::uint32_t width, std::uint32_t height) { resize(width, height); }

void WireGrid::resize(std::uint32_t width, std::uint32_t height) {
    cells_ = data::DataArray<std::uint8_t, 2>::create(data::Shape<2>{height, width});
    std::fill(cells_.mutable_data(), cells_.mutable_data() + cells_.size(),
              static_cast<std::uint8_t>(0));
    occupied_ = 0;
}

bool WireGrid::occupied(std::uint32_t x, std::uint32_t y) const noexcept {
    return in_range(x, y) && cells_.data()[index_of(x, y)] != 0;
}

bool WireGrid::occupy(std::uint32_t x, std::uint32_t y) {
    if (!in_range(x, y)) {
        return false;
    }
    std::uint8_t* cells = cells_.mutable_data();
    const std::size_t i = index_of(x, y);
    if (cells[i] != 0) {
        return false;
    }
    cells[i] = 1;
    ++occupied_;
    return true;
}

void WireGrid::release(std::uint32_t x, std::uint32_t y) {
    if (!in_range(x, y)) {
        return;
    }
    std::uint8_t* cells = cells_.mutable_data();
    const std::size_t i = index_of(x, y);
    if (cells[i] != 0) {
        cells[i] = 0;
        --occupied_;
    }
}

void WireGrid::clear() {
    if (!cells_.empty()) {
        std::fill(cells_.mutable_data(), cells_.mutable_data() + cells_.size(),
                  static_cast<std::uint8_t>(0));
    }
    occupied_ = 0;
}

bool WireGrid::can_occupy_h(std::uint32_t x0, std::uint32_t x1,
                            std::uint32_t y) const noexcept {
    if (x0 > x1) {
        std::swap(x0, x1);
    }
    if (y >= height() || x1 >= width()) {
        return false;
    }
    const std::uint8_t* cells = cells_.data();
    for (std::uint32_t x = x0; x <= x1; ++x) {
        if (cells[index_of(x, y)] != 0) {
            return false;
        }
    }
    return true;
}

bool WireGrid::can_occupy_v(std::uint32_t y0, std::uint32_t y1,
                            std::uint32_t x) const noexcept {
    if (y0 > y1) {
        std::swap(y0, y1);
    }
    if (x >= width() || y1 >= height()) {
        return false;
    }
    const std::uint8_t* cells = cells_.data();
    for (std::uint32_t y = y0; y <= y1; ++y) {
        if (cells[index_of(x, y)] != 0) {
            return false;
        }
    }
    return true;
}

std::size_t WireGrid::occupy_h(std::uint32_t x0, std::uint32_t x1, std::uint32_t y) {
    if (!can_occupy_h(x0, x1, y)) {
        return 0;
    }
    if (x0 > x1) {
        std::swap(x0, x1);
    }
    std::uint8_t* cells = cells_.mutable_data();
    for (std::uint32_t x = x0; x <= x1; ++x) {
        cells[index_of(x, y)] = 1;
        ++occupied_;
    }
    return static_cast<std::size_t>(x1 - x0) + 1;
}

std::size_t WireGrid::occupy_v(std::uint32_t y0, std::uint32_t y1, std::uint32_t x) {
    if (!can_occupy_v(y0, y1, x)) {
        return 0;
    }
    if (y0 > y1) {
        std::swap(y0, y1);
    }
    std::uint8_t* cells = cells_.mutable_data();
    for (std::uint32_t y = y0; y <= y1; ++y) {
        cells[index_of(x, y)] = 1;
        ++occupied_;
    }
    return static_cast<std::size_t>(y1 - y0) + 1;
}

}  // namespace termchart::graph
