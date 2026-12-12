// zbuffer.hpp —— 子像素深度缓冲：2×4 盲文格点阵 + 16.16 定点坐标 + 16 位深度键
//
// 可见性主路径（结构文档 5.5/8.5）：一格拆成 2×4 子像素；投影后立刻量化到
// 16.16 定点，深度归一化到 [0,65535] 整数。严格 less：同深度保留先写入者。
// 尺寸不变时 clear() 不重新分配，动画帧之间可复用。
#ifndef TERMCHART_CHART_SPATIAL3D_ZBUFFER_HPP
#define TERMCHART_CHART_SPATIAL3D_ZBUFFER_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/math/spatial3d/camera.hpp"

namespace termchart::chart::spatial3d {

inline constexpr int kSubX = 2;
inline constexpr int kSubY = 4;

class ZBuffer {
public:
    ZBuffer() = default;
    ZBuffer(std::size_t cols, std::size_t rows) { resize(cols, rows); }

    void resize(std::size_t cols, std::size_t rows) {
        const std::size_t w = cols * static_cast<std::size_t>(kSubX);
        const std::size_t h = rows * static_cast<std::size_t>(kSubY);
        if (w != w_ || h != h_) {
            w_ = w;
            h_ = h;
            depth_.assign(w * h, kFar);
        }
    }
    void clear() noexcept {
        std::fill(depth_.begin(), depth_.end(), kFar);
    }
    [[nodiscard]] bool empty() const noexcept { return depth_.empty(); }
    [[nodiscard]] std::size_t width() const noexcept { return w_; }
    [[nodiscard]] std::size_t height() const noexcept { return h_; }

    static std::uint16_t quantize_depth(double d) noexcept {
        if (!std::isfinite(d)) return kFar;
        const double k = util::clamp<double>(d, 0.0, 1.0);
        return static_cast<std::uint16_t>(k * static_cast<double>(kFar - 1));
    }

    // 画布坐标 → 16.16 定点 → 子像素坐标（量化后不再用浮点比较）。
    static std::int64_t fixed(double v) noexcept {
        const double c = util::clamp<double>(v, -1e7, 1e7);
        return static_cast<std::int64_t>(std::llround(c * 65536.0));
    }
    static double from_fixed(std::int64_t f) noexcept {
        return static_cast<double>(f) / 65536.0;
    }
    static int sub_x(double x) noexcept {
        return static_cast<int>(fixed(x) / 65536 / kSubX);
    }
    static int sub_y(double y) noexcept {
        return static_cast<int>(fixed(y) / 65536 / kSubY);
    }

    [[nodiscard]] std::uint16_t at(int sx, int sy) const noexcept {
        if (sx < 0 || sy < 0 || sx >= static_cast<int>(w_) || sy >= static_cast<int>(h_)) {
            return kFar;
        }
        return depth_[static_cast<std::size_t>(sy) * w_ + static_cast<std::size_t>(sx)];
    }

    // 严格 less 通过才写深度；返回是否通过。
    bool test_and_write(int sx, int sy, std::uint16_t d, bool write = true) noexcept {
        if (sx < 0 || sy < 0 || sx >= static_cast<int>(w_) || sy >= static_cast<int>(h_)) {
            return false;
        }
        const std::size_t i = static_cast<std::size_t>(sy) * w_ + static_cast<std::size_t>(sx);
        if (!(d < depth_[i])) return false;
        if (write) depth_[i] = d;
        return true;
    }

    [[nodiscard]] std::size_t visible_count() const noexcept {
        std::size_t n = 0;
        for (std::uint16_t d : depth_) {
            if (d != kFar) ++n;
        }
        return n;
    }

    static constexpr std::uint16_t kFar = 65535;

private:
    std::size_t w_ = 0;
    std::size_t h_ = 0;
    std::vector<std::uint16_t> depth_{};
};

}  // namespace termchart::chart::spatial3d

#endif
