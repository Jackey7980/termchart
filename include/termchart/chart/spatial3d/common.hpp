// common.hpp —— chart/spatial3d 共享的 3D 着色/取景辅助（header-only）
//
// scatter3d 与 surface3d 都用得到：深度→颜色着色（shade）与按包围盒自动取景
// （make_camera）。抽到独立头，保证 scatter.hpp / surface.hpp 都能独立 include。
#ifndef TERMCHART_CHART_SPATIAL3D_COMMON_HPP
#define TERMCHART_CHART_SPATIAL3D_COMMON_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "termchart/core/style.hpp"           // Color
#include "termchart/math/spatial3d/camera.hpp"  // Camera, kDeg2Rad
#include "termchart/math/strided_span.hpp"    // StridedSpan
#include "termchart/math/vec/vec3.hpp"        // Vec3
#include "termchart/scene/scene.hpp"          // Scene
#include "termchart/util/math.hpp"            // clamp

namespace termchart::chart::spatial3d {

using math::spatial3d::Camera;
using math::vec::Vec3;

// 图种统一返回：Scene 是唯一合法出口；notes 记录退化、抽稀、降级与拷贝记账。
// key 按插入序保存，保证逐字节可复现（不依赖哈希遍历）。
struct Notes {
    std::vector<std::pair<std::string, std::string>> items{};

    void set(std::string key, std::string value) {
        for (auto& item : items) {
            if (item.first == key) {
                item.second = std::move(value);
                return;
            }
        }
        items.emplace_back(std::move(key), std::move(value));
    }
    [[nodiscard]] bool has(const std::string& key) const noexcept {
        for (const auto& item : items) {
            if (item.first == key) return true;
        }
        return false;
    }
    [[nodiscard]] const std::string* get(const std::string& key) const noexcept {
        for (const auto& item : items) {
            if (item.first == key) return &item.second;
        }
        return nullptr;
    }
    [[nodiscard]] bool empty() const noexcept { return items.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return items.size(); }
};

struct ChartOutput {
    scene::Scene scene{};
    Notes notes{};

    [[nodiscard]] bool empty() const noexcept { return scene.empty(); }
};

inline void add_note(ChartOutput& out, std::string key, std::string value) {
    out.notes.set(std::move(key), std::move(value));
}

// 输入校验：非有限或 |v|>1e7 一律视为非法（结构文档 8.1）。
[[nodiscard]] constexpr bool valid_coord(double v) noexcept {
    return std::isfinite(v) && std::fabs(v) <= 1e7;
}
[[nodiscard]] inline bool valid(const Vec3& p) noexcept {
    return valid_coord(p.x) && valid_coord(p.y) && valid_coord(p.z);
}

// 带步长的二维视图：调用方必须显式交出 shape/strides，不做 DataArray→span 隐式转换。
template <class T>
[[nodiscard]] inline math::StridedSpan<const T, 2> as_view(
    std::span<const T> data, std::array<std::size_t, 2> shape,
    std::array<std::ptrdiff_t, 2> strides) noexcept {
    return math::StridedSpan<const T, 2>(data.data(), shape, strides);
}

inline ChartOutput rejected(const char* reason) {
    ChartOutput out;
    add_note(out, "rejected", reason);
    return out;
}

// 深度 t（0=近，1=远）→ 颜色：近处暖亮、远处冷暗。
inline Color shade(double t) noexcept {
    const double k = util::clamp<double>(t, 0.0, 1.0);
    const auto lerp_u8 = [](int a, int b, double kk) {
        return static_cast<std::uint8_t>(a + (b - a) * kk);
    };
    return Color::rgb(lerp_u8(255, 40, k), lerp_u8(210, 70, k), lerp_u8(80, 150, k));
}

// 自动取景：按点云/曲面包围盒居中、按半径定距离与近/远裁剪面。
inline Camera make_camera(double cols, double rows, double azimuth_deg, double elevation_deg,
                          double fovy_deg, const Vec3& center, double radius) noexcept {
    Camera cam;
    cam.aspect = cols / rows;
    cam.fovy_deg = fovy_deg;
    const double fovy = fovy_deg * math::spatial3d::kDeg2Rad;
    const double dist = radius / std::tan(fovy / 2.0) * 1.8;
    cam.near = std::max(0.01, dist - radius * 1.5);
    cam.far = dist + radius * 1.5;
    cam.target = center;
    cam.orbit(azimuth_deg, elevation_deg, dist);
    return cam;
}

}  // namespace termchart::chart::spatial3d

#endif  // TERMCHART_CHART_SPATIAL3D_COMMON_HPP
