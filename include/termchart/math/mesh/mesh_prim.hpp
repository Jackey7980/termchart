// mesh_prim —— math/mesh_prim.hpp —— 基础网格生成（header-only）
// math/mesh_prim.hpp —— 基础网格生成（header-only）
#ifndef TERMCHART_MATH_MESH_PRIM_HPP
#define TERMCHART_MATH_MESH_PRIM_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::mesh {

using Point3 = vec::Unit<3, double>;

struct Mesh {
    std::vector<Point3> vertices;
    std::vector<std::uint32_t> indices;  // 每三个一组为三角形
};

[[nodiscard]] inline Mesh grid_plane(std::size_t nx, std::size_t ny,
                                     double width = 1.0, double height = 1.0) noexcept {
    Mesh mesh;
    if (nx == 0 || ny == 0) return mesh;
    mesh.vertices.reserve((nx + 1) * (ny + 1));
    for (std::size_t y = 0; y <= ny; ++y) {
        for (std::size_t x = 0; x <= nx; ++x) {
            mesh.vertices.push_back({static_cast<double>(x) / static_cast<double>(nx) * width,
                                     static_cast<double>(y) / static_cast<double>(ny) * height,
                                     0.0});
        }
    }
    for (std::size_t y = 0; y < ny; ++y) {
        for (std::size_t x = 0; x < nx; ++x) {
            const auto a = static_cast<std::uint32_t>(y * (nx + 1) + x);
            const auto b = a + 1;
            const auto c = a + static_cast<std::uint32_t>(nx + 1);
            const auto d = c + 1;
            mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
        }
    }
    return mesh;
}

[[nodiscard]] inline Mesh uv_sphere(std::size_t segments, std::size_t rings,
                                    double radius = 1.0) noexcept {
    Mesh mesh;
    if (segments < 3 || rings < 2) return mesh;
    constexpr double kPi = 3.14159265358979323846;
    for (std::size_t ring = 0; ring <= rings; ++ring) {
        const double theta = kPi * static_cast<double>(ring) / static_cast<double>(rings);
        for (std::size_t seg = 0; seg <= segments; ++seg) {
            const double phi = 2.0 * kPi * static_cast<double>(seg) / static_cast<double>(segments);
            mesh.vertices.push_back({radius * std::sin(theta) * std::cos(phi),
                                     radius * std::sin(theta) * std::sin(phi),
                                     radius * std::cos(theta)});
        }
    }
    for (std::size_t ring = 0; ring < rings; ++ring) {
        for (std::size_t seg = 0; seg < segments; ++seg) {
            const auto a = static_cast<std::uint32_t>(ring * (segments + 1) + seg);
            const auto b = a + 1;
            const auto c = a + static_cast<std::uint32_t>(segments + 1);
            const auto d = c + 1;
            mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
        }
    }
    return mesh;
}

[[nodiscard]] inline Mesh cylinder(std::size_t segments, double radius = 1.0,
                                   double height = 1.0) noexcept {
    Mesh mesh;
    if (segments < 3) return mesh;
    constexpr double kPi = 3.14159265358979323846;
    for (std::size_t i = 0; i <= segments; ++i) {
        const double t = 2.0 * kPi * static_cast<double>(i) / static_cast<double>(segments);
        const double x = radius * std::cos(t), y = radius * std::sin(t);
        mesh.vertices.push_back({x, y, 0.0});
        mesh.vertices.push_back({x, y, height});
    }
    for (std::size_t i = 0; i < segments; ++i) {
        const auto a = static_cast<std::uint32_t>(2 * i);
        const auto b = a + 1;
        const auto c = a + 2;
        const auto d = a + 3;
        mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
    }
    return mesh;
}

[[nodiscard]] inline Mesh torus(std::size_t major_segments, std::size_t minor_segments,
                                double major_radius = 2.0,
                                double minor_radius = 0.5) noexcept {
    Mesh mesh;
    if (major_segments < 3 || minor_segments < 3) return mesh;
    constexpr double kPi = 3.14159265358979323846;
    for (std::size_t i = 0; i <= major_segments; ++i) {
        const double u = 2.0 * kPi * static_cast<double>(i) / static_cast<double>(major_segments);
        for (std::size_t j = 0; j <= minor_segments; ++j) {
            const double v = 2.0 * kPi * static_cast<double>(j) / static_cast<double>(minor_segments);
            const double r = major_radius + minor_radius * std::cos(v);
            mesh.vertices.push_back({r * std::cos(u), r * std::sin(u), minor_radius * std::sin(v)});
        }
    }
    for (std::size_t i = 0; i < major_segments; ++i) {
        for (std::size_t j = 0; j < minor_segments; ++j) {
            const auto a = static_cast<std::uint32_t>(i * (minor_segments + 1) + j);
            const auto b = a + 1;
            const auto c = a + static_cast<std::uint32_t>(minor_segments + 1);
            const auto d = c + 1;
            mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
        }
    }
    return mesh;
}

}  // namespace termchart::math::mesh

#endif  // TERMCHART_MATH_MESH_PRIM_HPP
