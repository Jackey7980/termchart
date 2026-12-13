// field.hpp —— 光栅器消费的标量强度场（FloatField）
//
// raster/ 的所有光栅器都把"连续标量场"当成输入：场里每格是一个 0..1 的强度
// （密度 / 高度 / 命中次数归一化后的值）。它不属于"位图"（那是 core/bitmap.hpp
// 的彩色像素缓冲），因此单独成文件，避免一个 bitmap.hpp 既当像素又当标量。
//
// 存储直接复用下层的二维数组 `data::DataArray<float, 2>`（行主序 + COW），
// 本类只保留光栅器要的那层语义（越界读 0、越界写忽略），不再自建
// vector + 宽高 + 索引算式。纯值类型（无虚函数、无堆外状态），列入 header_only。
#ifndef TERMCHART_IMAGE_FIELD_HPP
#define TERMCHART_IMAGE_FIELD_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "termchart/data/core/data_array.hpp"

namespace termchart::media::image {

// 行主序的 2D 强度场，值约定在 [0,1]。越界访问返回 0（方便光栅器按 subpixel
// 网格采样时忽略边缘外）。
class FloatField {
public:
    FloatField() = default;
    FloatField(std::uint32_t width, std::uint32_t height, float value = 0.0f) {
        resize(width, height, value);
    }

    void resize(std::uint32_t width, std::uint32_t height, float value = 0.0f) {
        if (width != this->width() || height != this->height()) {
            buf_ = data::DataArray<float, 2>::create(data::Shape<2>{height, width});
        }
        fill(value);
    }

    [[nodiscard]] std::uint32_t width() const noexcept {
        return static_cast<std::uint32_t>(buf_.shape()[1]);
    }
    [[nodiscard]] std::uint32_t height() const noexcept {
        return static_cast<std::uint32_t>(buf_.shape()[0]);
    }
    [[nodiscard]] bool empty() const noexcept { return buf_.empty(); }

    // 越界返回 0.0f（const 只读路径，光栅器依赖此行为）。
    [[nodiscard]] float at(std::uint32_t x, std::uint32_t y) const noexcept {
        if (x >= width() || y >= height()) {
            return 0.0f;
        }
        return buf_.data()[offset_of(x, y)];
    }

    // 写路径：调用方须保证在界内。
    [[nodiscard]] float& at(std::uint32_t x, std::uint32_t y) noexcept {
        return buf_.mutable_data()[offset_of(x, y)];
    }

    void set(std::uint32_t x, std::uint32_t y, float value) noexcept {
        if (x < width() && y < height()) {
            at(x, y) = value;
        }
    }

    void fill(float value) noexcept {
        if (buf_.empty()) {
            return;
        }
        float* cells = buf_.mutable_data();
        std::fill(cells, cells + buf_.size(), value);
    }

    [[nodiscard]] const float* data() const noexcept { return buf_.data(); }

private:
    [[nodiscard]] std::size_t offset_of(std::uint32_t x, std::uint32_t y) const noexcept {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(buf_.stride()[0]) +
               static_cast<std::size_t>(x);
    }

    data::DataArray<float, 2> buf_{};
};

}  // namespace termchart::media::image

#endif  // TERMCHART_IMAGE_FIELD_HPP
