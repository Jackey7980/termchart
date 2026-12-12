// projector.cpp —— IProjector 的 vtable 锚点 + Projector3D 的 Camera 转发
#include "termchart/chart/spatial3d/projector.hpp"

namespace termchart::chart::spatial3d {

IProjector::~IProjector() = default;

Projector3D::Projector3D(math::spatial3d::Camera camera) noexcept : camera_(camera) {}

Projected Projector3D::project(const Vec3& world, double vw, double vh) const noexcept {
    return camera_.project(world, vw, vh);
}

}  // namespace termchart::chart::spatial3d
