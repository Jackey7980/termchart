// csg.hpp —— 三角网格实体布尔（union / intersect / subtract，header-only）
//
// 算法：BSP 树（Naylor 的构造实体几何经典做法，即 csg.js 所采用的那一套）。
//   1. 把网格拆成"多边形汤"（每个三角形一个多边形，带所在平面）；
//   2. 用多边形集合建 BSP 树，`clipTo` 把一棵树的全部多边形裁到另一棵树的空间里；
//   3. union = a.clipTo(b) ∪ b.clipTo(a) ∪ (b ∩ a 的反面) ……
//      具体三步在 csg_boolean() 里给出，减法只是把 b 反转后再求交。
//   4. 多边形三角化回 Mesh3（扇形，weld 合并重复点）。
//
// 为什么不在这里做"精确谓词 + 鲁棒内核"：
//   本库是图表库，CSG 服务于"把两个几何体拼起来看形状"，不是 CAD 布尔运算。
//   BSP 对**已闭合、绕序一致**的网格是稳定可用的；退化输入（自相交、非流形、
//   缝隙）会给出一致但不保证水密的结果——这是明确的取舍，不是遗漏。
//
// 符号约定：多边形绕序 = 外法线右手定则，封闭实体用法线朝外。
#ifndef TERMCHART_MATH_SPATIAL3D_CSG_HPP
#define TERMCHART_MATH_SPATIAL3D_CSG_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

// ---------------------------------------------------------------------------
// 平面与多边形
// ---------------------------------------------------------------------------

struct CsgPlane {
    Vec3 normal{0.0, 0.0, 1.0};
    double w = 0.0;  // 平面方程：dot(normal, x) == w

    // 三点定平面；退化（共线/重合）时 valid() 为 false。
    [[nodiscard]] static CsgPlane from_points(const Vec3& a, const Vec3& b, const Vec3& c) noexcept {
        CsgPlane p;
        const Vec3 n = cross(b - a, c - a);
        const double len = n.length();
        if (!(len > 0.0)) {
            p.normal = Vec3{0.0, 0.0, 0.0};
            p.w = 0.0;
            return p;
        }
        p.normal = n * (1.0 / len);
        p.w = p.normal.dot(a);
        return p;
    }

    [[nodiscard]] bool valid() const noexcept { return normal.length() > 0.5; }

    [[nodiscard]] double distance(const Vec3& p) const noexcept { return normal.dot(p) - w; }

    void flip() noexcept {
        normal = -normal;
        w = -w;
    }
};

struct CsgPolygon {
    std::vector<Vec3> vertices;
    CsgPlane plane{};

    [[nodiscard]] bool valid() const noexcept { return vertices.size() >= 3 && plane.valid(); }

    void flip() noexcept {
        for (std::size_t i = 0, j = vertices.size(); i < --j; ++i) {
            const Vec3 tmp = vertices[i];
            vertices[i] = vertices[j];
            vertices[j] = tmp;
        }
        plane.flip();
    }
};

namespace detail {

// 把一个多边形按平面切分，分到四个桶（共面朝前 / 共面朝后 / 前 / 后）。
// eps 是"贴面"容差：|距离| <= eps 视为在平面上，避免薄片反复切分产生碎渣。
inline void csg_split_polygon(const CsgPlane& plane, const CsgPolygon& poly, double eps,
                              std::vector<CsgPolygon>& coplanar_front,
                              std::vector<CsgPolygon>& coplanar_back,
                              std::vector<CsgPolygon>& front,
                              std::vector<CsgPolygon>& back) {
    enum : int { kCoplanar = 0, kFront = 1, kBack = 2, kSpanning = 3 };

    int poly_type = kCoplanar;
    const std::size_t n = poly.vertices.size();
    std::vector<int> types(n, kCoplanar);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = plane.distance(poly.vertices[i]);
        const int type = (t < -eps) ? kBack : (t > eps ? kFront : kCoplanar);
        poly_type |= type;
        types[i] = type;
    }

    switch (poly_type) {
        case kCoplanar:
            ((plane.normal.dot(poly.plane.normal) > 0.0) ? coplanar_front : coplanar_back).push_back(poly);
            break;
        case kFront:
            front.push_back(poly);
            break;
        case kBack:
            back.push_back(poly);
            break;
        default: {
            CsgPolygon f;
            CsgPolygon b;
            f.plane = poly.plane;
            b.plane = poly.plane;
            f.vertices.reserve(n + 1);
            b.vertices.reserve(n + 1);
            for (std::size_t i = 0; i < n; ++i) {
                const std::size_t j = (i + 1) % n;
                const int ti = types[i];
                const int tj = types[j];
                const Vec3& vi = poly.vertices[i];
                const Vec3& vj = poly.vertices[j];
                if (ti != kBack) f.vertices.push_back(vi);
                if (ti != kFront) b.vertices.push_back(vi);
                if ((ti | tj) == kSpanning) {
                    const Vec3 d = vj - vi;
                    const double denom = plane.normal.dot(d);
                    if (denom != 0.0) {
                        const double t = (plane.w - plane.normal.dot(vi)) / denom;
                        const Vec3 v = vi + d * t;
                        f.vertices.push_back(v);
                        b.vertices.push_back(v);
                    }
                }
            }
            if (f.vertices.size() >= 3) front.push_back(std::move(f));
            if (b.vertices.size() >= 3) back.push_back(std::move(b));
            break;
        }
    }
}

inline void csg_append(std::vector<CsgPolygon>& dst, std::vector<CsgPolygon>&& src) {
    if (dst.empty()) {
        dst = std::move(src);
        return;
    }
    dst.insert(dst.end(), std::make_move_iterator(src.begin()), std::make_move_iterator(src.end()));
    src.clear();
}

}  // namespace detail

// ---------------------------------------------------------------------------
// BSP 节点
//
// 用显式栈而不是递归实现 build / invert / clipTo / clipPolygons：BSP 在退化网格上
// 可能退化成一条链（深度 ≈ 多边形数），递归写法在 O(1e5) 三角形上会爆栈。
// ---------------------------------------------------------------------------

class CsgNode {
public:
    CsgNode() = default;
    CsgNode(std::vector<CsgPolygon> polygons, double eps) : eps_(eps) { build(std::move(polygons)); }

    [[nodiscard]] bool empty() const noexcept { return !has_plane_; }

    void build(std::vector<CsgPolygon> polygons) {
        struct Frame {
            CsgNode* node = nullptr;
            std::vector<CsgPolygon> polys;
        };
        std::vector<Frame> stack;
        stack.push_back(Frame{this, std::move(polygons)});
        while (!stack.empty()) {
            Frame frame = std::move(stack.back());
            stack.pop_back();
            if (frame.polys.empty()) continue;
            CsgNode* node = frame.node;
            if (!node->has_plane_) {
                node->plane_ = frame.polys.front().plane;
                node->has_plane_ = true;
            }
            std::vector<CsgPolygon> front;
            std::vector<CsgPolygon> back;
            for (const CsgPolygon& poly : frame.polys) {
                detail::csg_split_polygon(node->plane_, poly, eps_, node->polygons_, node->polygons_, front, back);
            }
            frame.polys.clear();
            if (!front.empty()) {
                if (!node->front_) node->front_ = std::make_unique<CsgNode>();
                node->front_->eps_ = node->eps_;
                stack.push_back(Frame{node->front_.get(), std::move(front)});
            }
            if (!back.empty()) {
                if (!node->back_) node->back_ = std::make_unique<CsgNode>();
                node->back_->eps_ = node->eps_;
                stack.push_back(Frame{node->back_.get(), std::move(back)});
            }
        }
    }

    // 整棵树取反：平面翻转、多边形反绕序、前/后子树互换。
    void invert() {
        std::vector<CsgNode*> stack{this};
        while (!stack.empty()) {
            CsgNode* node = stack.back();
            stack.pop_back();
            for (CsgPolygon& poly : node->polygons_) poly.flip();
            if (node->has_plane_) node->plane_.flip();
            std::swap(node->front_, node->back_);
            if (node->front_) stack.push_back(node->front_.get());
            if (node->back_) stack.push_back(node->back_.get());
        }
    }

    // 把多边形集合裁到本树表示的空间内：落在后侧且无后子树可去的部分被丢弃。
    [[nodiscard]] std::vector<CsgPolygon> clip_polygons(const std::vector<CsgPolygon>& polygons) const {
        std::vector<CsgPolygon> out;
        if (polygons.empty()) return out;

        struct Frame {
            const CsgNode* node = nullptr;
            std::vector<CsgPolygon> polys;
        };
        std::vector<Frame> stack;
        stack.push_back(Frame{this, polygons});
        while (!stack.empty()) {
            Frame frame = std::move(stack.back());
            stack.pop_back();
            const CsgNode* node = frame.node;
            if (!node->has_plane_) {
                detail::csg_append(out, std::move(frame.polys));
                continue;
            }
            std::vector<CsgPolygon> front;
            std::vector<CsgPolygon> back;
            for (const CsgPolygon& poly : frame.polys) {
                detail::csg_split_polygon(node->plane_, poly, eps_, front, back, front, back);
            }
            frame.polys.clear();
            if (node->front_) {
                if (!front.empty()) stack.push_back(Frame{node->front_.get(), std::move(front)});
            } else {
                detail::csg_append(out, std::move(front));
            }
            // back 侧：有后子树就继续下沉，否则丢弃（这就是"裁掉"）。
            if (node->back_ && !back.empty()) stack.push_back(Frame{node->back_.get(), std::move(back)});
        }
        return out;
    }

    // 用另一棵树裁剪本树（含全部子树）。
    void clip_to(const CsgNode& bsp) {
        std::vector<CsgNode*> stack{this};
        while (!stack.empty()) {
            CsgNode* node = stack.back();
            stack.pop_back();
            node->polygons_ = bsp.clip_polygons(node->polygons_);
            if (node->front_) stack.push_back(node->front_.get());
            if (node->back_) stack.push_back(node->back_.get());
        }
    }

    [[nodiscard]] std::vector<CsgPolygon> all_polygons() const {
        std::vector<CsgPolygon> out;
        std::vector<const CsgNode*> stack{this};
        while (!stack.empty()) {
            const CsgNode* node = stack.back();
            stack.pop_back();
            out.insert(out.end(), node->polygons_.begin(), node->polygons_.end());
            if (node->front_) stack.push_back(node->front_.get());
            if (node->back_) stack.push_back(node->back_.get());
        }
        return out;
    }

private:
    CsgPlane plane_{};
    bool has_plane_ = false;
    double eps_ = 1e-9;
    std::vector<CsgPolygon> polygons_;
    std::unique_ptr<CsgNode> front_;
    std::unique_ptr<CsgNode> back_;
};

// ---------------------------------------------------------------------------
// 网格 ↔ 多边形汤
// ---------------------------------------------------------------------------

// 把网格三角形转成多边形；退化三角形（面积 ~ 0）与非法索引被丢弃。
inline std::vector<CsgPolygon> mesh_to_polygons(const Mesh3& mesh) {
    std::vector<CsgPolygon> out;
    out.reserve(mesh.triangle_count());
    const std::size_t vertex_count = mesh.positions.size();
    for (std::size_t t = 0; t < mesh.triangle_count(); ++t) {
        const std::uint32_t ia = mesh.indices[t * 3];
        const std::uint32_t ib = mesh.indices[t * 3 + 1];
        const std::uint32_t ic = mesh.indices[t * 3 + 2];
        if (ia >= vertex_count || ib >= vertex_count || ic >= vertex_count) continue;
        const Vec3& a = mesh.positions[ia];
        const Vec3& b = mesh.positions[ib];
        const Vec3& c = mesh.positions[ic];
        CsgPolygon poly;
        poly.plane = CsgPlane::from_points(a, b, c);
        if (!poly.plane.valid()) continue;
        poly.vertices = {a, b, c};
        out.push_back(std::move(poly));
    }
    return out;
}

// 多边形汤 → 三角网格：每块多边形按扇形三角化，最后按容差合并重复顶点。
// weld_tolerance 默认 0（只做上面那次精确去重）：Mesh3::weld 是 O(V²) 的，
// 大网格上默认容差合并会喧宾夺主；需要时由调用方显式给容差。
inline Mesh3 polygons_to_mesh(const std::vector<CsgPolygon>& polygons, double weld_tolerance = 0.0) {
    Mesh3 mesh;
    std::size_t total = 0;
    for (const CsgPolygon& p : polygons) total += (p.vertices.size() >= 3) ? p.vertices.size() : 0;
    mesh.positions.reserve(total);
    mesh.indices.reserve(total * 3);

    std::vector<CsgPolygon> valid;
    valid.reserve(polygons.size());
    for (const CsgPolygon& p : polygons) {
        if (!p.valid()) continue;
        valid.push_back(p);
    }

    // 先按浮点位模式精确去重（成本 O(1)/顶点），再交给 weld 做容差合并——
    // BSP 切分产生的交点在不同多边形里是同一组 double，精确去重能吃掉绝大多数重复。
    struct Key {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        bool operator==(const Key&) const = default;
    };
    struct KeyHash {
        std::size_t operator()(const Key& k) const noexcept {
            std::size_t h = 0xcbf29ce484222325ull;
            const double v[3] = {k.x, k.y, k.z};
            for (double d : v) {
                std::uint64_t bits = 0;
                static_assert(sizeof(bits) == sizeof(d), "double 必须是 8 字节");
                std::memcpy(&bits, &d, sizeof(bits));
                h = (h ^ bits) * 0x100000001b3ull;
            }
            return h;
        }
    };
    std::unordered_map<Key, std::uint32_t, KeyHash> lookup;
    lookup.reserve(total);
    std::vector<std::uint32_t> local;
    for (const CsgPolygon& p : valid) {
        local.assign(p.vertices.size(), 0);
        for (std::size_t i = 0; i < p.vertices.size(); ++i) {
            const Vec3& v = p.vertices[i];
            const Key key{v.x, v.y, v.z};
            const auto [it, inserted] =
                lookup.try_emplace(key, static_cast<std::uint32_t>(mesh.positions.size()));
            if (inserted) mesh.positions.push_back(v);
            local[i] = it->second;
        }
        for (std::size_t i = 1; i + 1 < p.vertices.size(); ++i) {
            mesh.add_triangle(local[0], local[i], local[i + 1]);
        }
    }
    if (weld_tolerance > 0.0) mesh.weld(weld_tolerance);
    return mesh;
}

// ---------------------------------------------------------------------------
// 布尔运算
// ---------------------------------------------------------------------------

enum class CsgOp { union_shape, intersect, subtract };

namespace detail {

inline double csg_scale_epsilon(const std::vector<CsgPolygon>& a, const std::vector<CsgPolygon>& b) {
    double hi = 0.0;
    for (const auto* list : {&a, &b}) {
        for (const CsgPolygon& p : *list) {
            for (const Vec3& v : p.vertices) {
                hi = std::fmax(hi, std::fmax(std::fabs(v.x), std::fmax(std::fabs(v.y), std::fabs(v.z))));
            }
        }
    }
    // 相对容差：坐标量级 1e3 时约 1e-6，量级 1 时 1e-9 —— 与单精度几何误差同阶。
    return std::fmax(1e-12, hi * 1e-9);
}

}  // namespace detail

inline std::vector<CsgPolygon> polygons_boolean(const std::vector<CsgPolygon>& a,
                                                const std::vector<CsgPolygon>& b, CsgOp op) {
    if (a.empty()) return (op == CsgOp::union_shape) ? b : std::vector<CsgPolygon>{};
    if (b.empty()) return (op == CsgOp::intersect) ? std::vector<CsgPolygon>{} : a;

    const double eps = detail::csg_scale_epsilon(a, b);
    CsgNode na(a, eps);
    CsgNode nb(b, eps);

    switch (op) {
        case CsgOp::union_shape: {
            na.clip_to(nb);
            nb.clip_to(na);
            // b 落进 a 内部的那层壳要反过来，否则会在实体内部留一层朝外的面。
            nb.invert();
            nb.clip_to(na);
            nb.invert();
            na.build(nb.all_polygons());
            return na.all_polygons();
        }
        case CsgOp::intersect: {
            na.invert();
            nb.clip_to(na);
            nb.invert();
            na.clip_to(nb);
            nb.clip_to(na);
            na.build(nb.all_polygons());
            na.invert();
            return na.all_polygons();
        }
        case CsgOp::subtract: {
            na.invert();
            na.clip_to(nb);
            nb.clip_to(na);
            nb.invert();
            nb.clip_to(na);
            nb.invert();
            na.build(nb.all_polygons());
            na.invert();
            return na.all_polygons();
        }
    }
    return {};
}

// 网格级布尔：内部走多边形汤，输出三角网格。
inline Mesh3 csg_boolean(const Mesh3& a, const Mesh3& b, CsgOp op, double weld_tolerance = 1e-9) {
    const std::vector<CsgPolygon> pa = mesh_to_polygons(a);
    const std::vector<CsgPolygon> pb = mesh_to_polygons(b);
    return polygons_to_mesh(polygons_boolean(pa, pb, op), weld_tolerance);
}

[[nodiscard]] inline Mesh3 csg_union(const Mesh3& a, const Mesh3& b) {
    return csg_boolean(a, b, CsgOp::union_shape);
}

[[nodiscard]] inline Mesh3 csg_intersect(const Mesh3& a, const Mesh3& b) {
    return csg_boolean(a, b, CsgOp::intersect);
}

// 注意方向：csg_subtract(a, b) = a - b（从 a 里挖掉 b）。
[[nodiscard]] inline Mesh3 csg_subtract(const Mesh3& a, const Mesh3& b) {
    return csg_boolean(a, b, CsgOp::subtract);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CSG_HPP
