// colr_v1.cpp —— COLR version 1 Paint 图解析与渲染（OpenType 1.9.1）
#include "src/font/parse/colr_v1.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "termchart/core/bitmap.hpp"

namespace termchart::font::parse::detail {
namespace {

using Color = std::array<std::uint8_t, 4>;
using ColorF = std::array<float, 4>;  // straight RGBA, [0,1]

constexpr std::size_t kMaxDepth = 32;
constexpr std::size_t kMaxNodes = 4096;
constexpr int kSuper = 4;

bool in_bounds(std::uint64_t off, std::uint64_t count, std::size_t size) noexcept {
    return off <= size && count <= size - off;
}
std::uint8_t rd8(const std::uint8_t* p) noexcept { return p[0]; }
std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}
std::uint32_t rd24(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 16) |
           (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
}
std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}
std::int16_t rd16s(const std::uint8_t* p) noexcept { return static_cast<std::int16_t>(rd16(p)); }
double f2dot14(const std::uint8_t* p) noexcept { return static_cast<double>(rd16s(p)) / 16384.0; }
double clamp01(double v) noexcept { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }

ColorF to_float(const Color& c) noexcept {
    return {c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, c[3] / 255.0f};
}

struct Affine {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
};
Affine compose(const Affine& outer, const Affine& inner) noexcept {
    return {outer.a * inner.a + outer.c * inner.b,
            outer.b * inner.a + outer.d * inner.b,
            outer.a * inner.c + outer.c * inner.d,
            outer.b * inner.c + outer.d * inner.d,
            outer.a * inner.e + outer.c * inner.f + outer.e,
            outer.b * inner.e + outer.d * inner.f + outer.f};
}
void apply(const Affine& m, double x, double y, double& ox, double& oy) noexcept {
    ox = m.a * x + m.c * y + m.e;
    oy = m.b * x + m.d * y + m.f;
}

struct Layer {
    std::size_t w = 0, h = 0;
    std::vector<ColorF> px{};
    void clear() { px.assign(w * h, ColorF{0, 0, 0, 0}); }
    bool empty() const noexcept { return px.empty(); }
};

struct Stop {
    double offset = 0.0;
    ColorF color{0, 0, 0, 0};
};

// ColorLine：extend 0=pad, 1=repeat, 2=reflect
ColorF extend_color(const std::vector<Stop>& stops, std::uint8_t extend, double t) noexcept {
    if (stops.empty()) return {0, 0, 0, 0};
    const double lo = stops.front().offset;
    const double hi = stops.back().offset;
    const double span = hi - lo;
    if (span <= 0.0) {
        return extend == 0 ? (t < lo ? stops.front().color : stops.back().color) : ColorF{0, 0, 0, 0};
    }
    double u = (t - lo) / span;
    if (extend == 1) {
        u = u - std::floor(u);
    } else if (extend == 2) {
        const double f = u - std::floor(u);
        const std::uint64_t k = static_cast<std::uint64_t>(std::floor(u));
        u = (k % 2 == 0) ? f : (1.0 - f);
    } else {
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
    }
    t = lo + u * span;
    for (std::size_t i = 1; i < stops.size(); ++i) {
        if (t <= stops[i].offset || i + 1 == stops.size()) {
            const double d = stops[i].offset - stops[i - 1].offset;
            const double f = d <= 0.0 ? 1.0 : clamp01((t - stops[i - 1].offset) / d);
            ColorF out{};
            for (std::size_t k = 0; k < 4; ++k) {
                out[k] = stops[i - 1].color[k] * (1.0f - static_cast<float>(f)) +
                         stops[i].color[k] * static_cast<float>(f);
            }
            return out;
        }
    }
    return stops.back().color;
}

// W3C Compositing and Blending Level 1，straight RGBA
ColorF composite_pixel(ColorF src, ColorF dst, std::uint8_t mode) noexcept {
    const float sa = src[3], da = dst[3];
    ColorF cb{0, 0, 0, 0};
    if (mode <= 12) {
        // Porter-Duff
        float as = 0, ad = 0;
        switch (mode) {
            case 0: as = 0; ad = 0; break;                       // CLEAR
            case 1: as = 1; ad = 0; break;                       // SRC
            case 2: as = 0; ad = 1; break;                       // DST
            case 3: as = 1; ad = 1 - sa; break;                  // SRC_OVER
            case 4: as = 1 - da; ad = 1; break;                  // DST_OVER
            case 5: as = da; ad = 0; break;                      // SRC_IN
            case 6: as = 0; ad = sa; break;                      // DST_IN
            case 7: as = 1 - da; ad = 0; break;                  // SRC_OUT
            case 8: as = 0; ad = 1 - sa; break;                  // DST_OUT
            case 9: as = da; ad = 1 - sa; break;                 // SRC_ATOP
            case 10: as = 1 - da; ad = sa; break;                // DST_ATOP
            case 11: as = 1 - da; ad = 1 - sa; break;            // XOR
            case 12: as = 1; ad = 1; break;                      // PLUS
            default: break;
        }
        const float ao = sa * as + da * ad;
        if (ao <= 0.0f) return {0, 0, 0, 0};
        for (std::size_t k = 0; k < 3; ++k) {
            cb[k] = (src[k] * sa * as + dst[k] * da * ad) / ao;
        }
        cb[3] = mode == 12 ? std::min(1.0f, sa + da) : ao;
        return cb;
    }
    // 混合模式：B(Cb, Cs) 与 Porter-Duff SRC_OVER 组合
    const float sr = src[0], sg = src[1], sb = src[2];
    const float dr = dst[0], dg = dst[1], db = dst[2];
    float br = sr, bg = sg, bb = sb;
    auto mix = [](float b, float s, float m) { return b * (1.0f - s) + s * m; };
    auto lum = [](float r, float g, float b) { return 0.3f * r + 0.59f * g + 0.11f * b; };
    auto sat = [&](float r, float g, float b) { return std::max({r, g, b}) - std::min({r, g, b}); };
    auto setlum = [&](float r, float g, float b, float l) {
        const float d = l - lum(r, g, b);
        return std::array<float, 3>{static_cast<float>(clamp01(static_cast<double>(r + d))),
                                    static_cast<float>(clamp01(static_cast<double>(g + d))),
                                    static_cast<float>(clamp01(static_cast<double>(b + d)))};
    };
    auto setsat = [&](float r, float g, float b, float s) {
        const float l = lum(r, g, b);
        const float old = sat(r, g, b);
        if (old <= 0.0f) return std::array<float, 3>{l, l, l};
        const float k = s / old;
        return std::array<float, 3>{static_cast<float>(clamp01(static_cast<double>(l + (r - l) * k))),
                                    static_cast<float>(clamp01(static_cast<double>(l + (g - l) * k))),
                                    static_cast<float>(clamp01(static_cast<double>(l + (b - l) * k)))};
    };
    switch (mode) {
        case 13: br = 1 - (1 - dr) * (1 - sr); bg = 1 - (1 - dg) * (1 - sg); bb = 1 - (1 - db) * (1 - sb); break;
        case 14: br = mix(dr, sr, dr < 0.5f ? 2 * dr * sr : 1 - 2 * (1 - dr) * (1 - sr));
                 bg = mix(dg, sg, dg < 0.5f ? 2 * dg * sg : 1 - 2 * (1 - dg) * (1 - sg));
                 bb = mix(db, sb, db < 0.5f ? 2 * db * sb : 1 - 2 * (1 - db) * (1 - sb)); break;
        case 15: br = std::min(dr, sr); bg = std::min(dg, sg); bb = std::min(db, sb); break;
        case 16: br = std::max(dr, sr); bg = std::max(dg, sg); bb = std::max(db, sb); break;
        case 17: br = dr >= 1 ? 1 : (sr <= 0 ? 0 : std::min(1.0f, dr / (1 - sr)));
                 bg = dg >= 1 ? 1 : (sg <= 0 ? 0 : std::min(1.0f, dg / (1 - sg)));
                 bb = db >= 1 ? 1 : (sb <= 0 ? 0 : std::min(1.0f, db / (1 - sb))); break;
        case 18: br = dr <= 0 ? 0 : (sr >= 1 ? 1 : std::min(1.0f, 1 - (1 - dr) / sr));
                 bg = dg <= 0 ? 0 : (sg >= 1 ? 1 : std::min(1.0f, 1 - (1 - dg) / sg));
                 bb = db <= 0 ? 0 : (sb >= 1 ? 1 : std::min(1.0f, 1 - (1 - db) / sb)); break;
        case 19: br = sr < 0.5f ? 2 * dr * sr : 1 - 2 * (1 - dr) * (1 - sr);
                 bg = sg < 0.5f ? 2 * dg * sg : 1 - 2 * (1 - dg) * (1 - sg);
                 bb = sb < 0.5f ? 2 * db * sb : 1 - 2 * (1 - db) * (1 - sb); break;
        case 20: {
            auto soft = [](float b, float s) {
                if (s <= 0.5f) return b - (1 - 2 * s) * b * (1 - b);
                const float d = b <= 0.25f ? ((16 * b - 12) * b + 4) * b : std::sqrt(b);
                return b + (2 * s - 1) * (d - b);
            };
            br = soft(dr, sr); bg = soft(dg, sg); bb = soft(db, sb); break;
        }
        case 21: br = std::abs(dr - sr); bg = std::abs(dg - sg); bb = std::abs(db - sb); break;
        case 22: br = dr + sr - 2 * dr * sr; bg = dg + sg - 2 * dg * sg; bb = db + sb - 2 * db * sb; break;
        case 23: br = dr * sr; bg = dg * sg; bb = db * sb; break;
        case 24: {  // HUE = SetLum(SetSat(Cb, Sat(Cs)), Lum(Cb))
            auto t = setsat(dr, dg, db, sat(sr, sg, sb));
            auto a = setlum(t[0], t[1], t[2], lum(dr, dg, db));
            br = a[0]; bg = a[1]; bb = a[2]; break;
        }
        case 25: {  // SATURATION = SetSat(SetLum(Cb, Lum(Cs)), Sat(Cb))
            auto t = setlum(dr, dg, db, lum(sr, sg, sb));
            auto a = setsat(t[0], t[1], t[2], sat(dr, dg, db));
            br = a[0]; bg = a[1]; bb = a[2]; break;
        }
        case 26: {  // COLOR = SetLum(Cs, Lum(Cb))
            auto a = setlum(sr, sg, sb, lum(dr, dg, db));
            br = a[0]; bg = a[1]; bb = a[2]; break;
        }
        case 27: {  // LUMINOSITY = SetLum(Cb, Lum(Cs))
            auto a = setlum(dr, dg, db, lum(sr, sg, sb));
            br = a[0]; bg = a[1]; bb = a[2]; break;
        }
        default: break;
    }
    const float ao = sa + da * (1 - sa);
    if (ao <= 0.0f) return {0, 0, 0, 0};
    for (std::size_t k = 0; k < 3; ++k) {
        const float bc = (k == 0 ? br : k == 1 ? bg : bb);
        cb[k] = (src[k] * sa + mix(dr, bc, sr) * da * (1 - sa)) / ao;
    }
    cb[3] = ao;
    return cb;
}

struct Renderer {
    const ColrV1& data;
    const FontBackend& inner;
    explicit Renderer(const ColrV1& d, const FontBackend& i) noexcept : data(d), inner(i) {}
    double scale = 1.0;
    double px_request = 1.0;
    int origin_x = 0, origin_y = 0;  // 画布左上角（像素坐标，y 向下）
    std::size_t w = 0, h = 0;
    std::size_t nodes = 0;
    std::vector<std::size_t> path{};

    // 轮廓 → coverage mask（4x4 超采样，非零环绕）
    std::vector<float> rasterize_mask(std::uint16_t gid, const Affine& xf) const noexcept {
        std::vector<float> mask(w * h, 0.0f);
        auto outline = inner.glyph_outline_id(gid, px_request);
        if (!outline) return mask;
        struct Edge { double x0, y0, x1, y1; int dir; };
        std::vector<Edge> edges;
        for (const auto& contour : outline->contours) {
            for (std::size_t i = 0; i < contour.size(); ++i) {
                const Point& p0 = contour[i];
                const Point& p1 = contour[(i + 1) % contour.size()];
                double x0, y0, x1, y1;
                apply(xf, p0.x, p0.y, x0, y0);
                apply(xf, p1.x, p1.y, x1, y1);
                x0 -= origin_x; y0 -= origin_y;
                x1 -= origin_x; y1 -= origin_y;
                if (y0 != y1) edges.push_back({x0, y0, x1, y1, y1 > y0 ? 1 : -1});
            }
        }
        if (edges.empty()) return mask;
        for (std::size_t py = 0; py < h; ++py) {
            for (std::size_t px = 0; px < w; ++px) {
                int inside = 0;
                for (int sy = 0; sy < kSuper; ++sy) {
                    for (int sx = 0; sx < kSuper; ++sx) {
                        const double qy = static_cast<double>(py) + (sy + 0.5) / kSuper;
                        const double qx = static_cast<double>(px) + (sx + 0.5) / kSuper;
                        int winding = 0;
                        for (const Edge& e : edges) {
                            if ((e.y0 <= qy) == (e.y1 <= qy)) continue;
                            const double xc = e.x0 + (e.x1 - e.x0) * (qy - e.y0) / (e.y1 - e.y0);
                            if (xc > qx) winding += e.dir;
                        }
                        if (winding != 0) ++inside;
                    }
                }
                mask[py * w + px] = static_cast<float>(inside) / static_cast<float>(kSuper * kSuper);
            }
        }
        return mask;
    }

    Color palette_color(std::uint16_t idx, float alpha) const noexcept {
        if (idx == 0xFFFFu) {
            return {255, 255, 255,
                    static_cast<std::uint8_t>(static_cast<float>(clamp01(alpha)) * 255.0f)};
        }
        if (idx >= data.palette.size()) return {0, 0, 0, 0};
        const auto& c = data.palette[idx];
        const float a = static_cast<float>(clamp01(alpha)) * (c[3] / 255.0f);
        return {c[0], c[1], c[2],
                static_cast<std::uint8_t>(static_cast<float>(clamp01(a)) * 255.0f)};
    }

    std::vector<Stop> read_color_line(std::size_t paint_off, std::uint32_t line_rel,
                                      std::uint8_t& extend) const noexcept {
        std::vector<Stop> stops;
        const std::size_t base = paint_off + line_rel;
        const auto& d = data.bytes;
        if (!in_bounds(base, 3, d.size())) return stops;
        extend = rd8(d.data() + base);
        const std::uint16_t count = rd16(d.data() + base + 1);
        const std::uint64_t rec = count * 6ULL;
        if (!in_bounds(base + 3, rec, d.size())) return {};
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint8_t* p = d.data() + base + 3 + 6 * i;
            Stop s;
            s.offset = f2dot14(p);
            s.color = to_float(palette_color(rd16(p + 2), static_cast<float>(f2dot14(p + 4))));
            stops.push_back(s);
        }
        std::stable_sort(stops.begin(), stops.end(),
                         [](const Stop& a, const Stop& b) { return a.offset < b.offset; });
        return stops;
    }

    Layer render_paint(std::size_t off, const Affine& xf, const std::vector<float>* clip,
                       int depth) noexcept {
        Layer out;
        out.w = w; out.h = h;
        out.clear();
        const auto& d = data.bytes;
        if (depth > static_cast<int>(kMaxDepth) || ++nodes > kMaxNodes) return out;
        if (std::find(path.begin(), path.end(), off) != path.end()) return out;  // 环检测
        if (!in_bounds(off, 1, d.size())) return out;
        path.push_back(off);
        const std::uint8_t fmt = rd8(d.data() + off);
        auto child_off = [&](std::uint32_t rel) -> std::size_t {
            return rel == 0 ? d.size() : off + rel;
        };
        switch (fmt) {
            case 1: {  // PaintColrLayers
                if (!in_bounds(off, 6, d.size())) break;
                const std::uint8_t nl = rd8(d.data() + off + 1);
                const std::uint32_t first = rd32(d.data() + off + 2);
                if (data.layer_list_off == 0 ||
                    !in_bounds(data.layer_list_off, 4, d.size())) break;
                const std::uint32_t total = rd32(d.data() + data.layer_list_off);
                if (!in_bounds(data.layer_list_off + 4, 4ULL * total, d.size()) ||
                    first > total || nl > total - first) break;
                for (std::uint32_t i = 0; i < nl; ++i) {
                    const std::uint32_t rel = rd32(d.data() + data.layer_list_off + 4 + 4 * (first + i));
                    if (!in_bounds(data.layer_list_off, rel, d.size())) break;
                    Layer sub = render_paint(data.layer_list_off + rel, xf, clip, depth + 1);
                    for (std::size_t k = 0; k < out.px.size(); ++k) {
                        out.px[k] = composite_pixel(sub.px[k], out.px[k], 3);
                    }
                }
                break;
            }
            case 2: {  // PaintSolid
                if (!in_bounds(off, 5, d.size())) break;
                const ColorF c = to_float(palette_color(rd16(d.data() + off + 1),
                                                        static_cast<float>(f2dot14(d.data() + off + 3))));
                for (std::size_t k = 0; k < out.px.size(); ++k) {
                    out.px[k] = clip ? ColorF{c[0], c[1], c[2], c[3] * (*clip)[k]} : c;
                }
                break;
            }
            case 4: {  // PaintLinearGradient
                if (!in_bounds(off, 16, d.size())) break;
                const std::uint32_t rel = rd24(d.data() + off + 1);
                const double x0 = rd16s(d.data() + off + 4) * scale;
                const double y0 = -rd16s(d.data() + off + 6) * scale;
                const double x1 = rd16s(d.data() + off + 8) * scale;
                const double y1 = -rd16s(d.data() + off + 10) * scale;
                const double vx = x1 - x0, vy = y1 - y0;
                const double v2 = vx * vx + vy * vy;
                std::uint8_t ext = 0;
                const auto stops = read_color_line(off, rel, ext);
                if (v2 <= 0.0 || stops.empty()) break;
                for (std::size_t py = 0; py < h; ++py) {
                    for (std::size_t px = 0; px < w; ++px) {
                        const std::size_t k = py * w + px;
                        if (clip && (*clip)[k] <= 0.0f) continue;
                        const double qx = static_cast<double>(origin_x) + static_cast<double>(px) + 0.5;
                        const double qy = static_cast<double>(origin_y) + static_cast<double>(py) + 0.5;
                        const double t = ((qx - x0) * vx + (qy - y0) * vy) / v2;
                        ColorF c = extend_color(stops, ext, t);
                        if (clip) c[3] *= (*clip)[k];
                        out.px[k] = c;
                    }
                }
                break;
            }
            case 6: {  // PaintRadialGradient
                if (!in_bounds(off, 18, d.size())) break;
                const std::uint32_t rel = rd24(d.data() + off + 1);
                const double x0 = rd16s(d.data() + off + 4) * scale;
                const double y0 = -rd16s(d.data() + off + 6) * scale;
                const double r0 = rd16(d.data() + off + 8) * scale;
                const double x1 = rd16s(d.data() + off + 10) * scale;
                const double y1 = -rd16s(d.data() + off + 12) * scale;
                const double r1 = rd16(d.data() + off + 14) * scale;
                std::uint8_t ext = 0;
                const auto stops = read_color_line(off, rel, ext);
                if (stops.empty() || (x0 == x1 && y0 == y1 && r0 == r1)) break;
                const double dx = x1 - x0, dy = y1 - y0, dr = r1 - r0;
                const double A = dx * dx + dy * dy - dr * dr;
                for (std::size_t py = 0; py < h; ++py) {
                    for (std::size_t px = 0; px < w; ++px) {
                        const std::size_t k = py * w + px;
                        if (clip && (*clip)[k] <= 0.0f) continue;
                        const double qx = static_cast<double>(origin_x) + static_cast<double>(px) + 0.5 - x0;
                        const double qy = static_cast<double>(origin_y) + static_cast<double>(py) + 0.5 - y0;
                        const double B = -2.0 * (qx * dx + qy * dy + r0 * dr);
                        const double C = qx * qx + qy * qy - r0 * r0;
                        double wv = std::numeric_limits<double>::quiet_NaN();
                        if (std::abs(A) < 1e-9) {
                            if (std::abs(B) > 1e-9) wv = -C / B;
                        } else {
                            const double disc = B * B - 4 * A * C;
                            if (disc >= 0.0) {
                                const double sq = std::sqrt(disc);
                                const double root1 = (-B + sq) / (2 * A);
                                const double root2 = (-B - sq) / (2 * A);
                                wv = std::max(root1, root2);
                            }
                        }
                        if (!std::isfinite(wv) || (r0 + dr * wv) <= 0.0) continue;
                        ColorF c = extend_color(stops, ext, wv);
                        if (clip) c[3] *= (*clip)[k];
                        out.px[k] = c;
                    }
                }
                break;
            }
            case 8: {  // PaintSweepGradient
                if (!in_bounds(off, 12, d.size())) break;
                const std::uint32_t rel = rd24(d.data() + off + 1);
                const double cx = rd16s(d.data() + off + 4) * scale;
                const double cy = -rd16s(d.data() + off + 6) * scale;
                const double start = (f2dot14(d.data() + off + 8) + 1.0) * 180.0;
                const double end = (f2dot14(d.data() + off + 10) + 1.0) * 180.0;
                std::uint8_t ext = 0;
                const auto stops = read_color_line(off, rel, ext);
                if (stops.empty() || start == end) break;
                for (std::size_t py = 0; py < h; ++py) {
                    for (std::size_t px = 0; px < w; ++px) {
                        const std::size_t k = py * w + px;
                        if (clip && (*clip)[k] <= 0.0f) continue;
                        const double qx = static_cast<double>(origin_x) + static_cast<double>(px) + 0.5 - cx;
                        const double qy = -(static_cast<double>(origin_y) + static_cast<double>(py) + 0.5 - cy);  // y 向上
                        double deg = std::atan2(qy, qx) * 180.0 / 3.14159265358979323846;
                        if (deg < 0.0) deg += 360.0;
                        const double t = (deg - start) / (end - start);
                        ColorF c = extend_color(stops, ext, t);
                        if (clip) c[3] *= (*clip)[k];
                        out.px[k] = c;
                    }
                }
                break;
            }
            case 10: {  // PaintGlyph
                if (!in_bounds(off, 6, d.size())) break;
                const std::uint32_t rel = rd24(d.data() + off + 1);
                const std::uint16_t gid = rd16(d.data() + off + 4);
                std::vector<float> mask = rasterize_mask(gid, xf);
                if (clip) {
                    for (std::size_t k = 0; k < mask.size(); ++k) mask[k] *= (*clip)[k];
                }
                Layer sub = render_paint(child_off(rel), xf, &mask, depth + 1);
                out = std::move(sub);
                break;
            }
            case 11: {  // PaintColrGlyph
                if (!in_bounds(off, 3, d.size())) break;
                const std::uint16_t ref = rd16(d.data() + off + 1);
                if (data.base_list_off == 0 ||
                    !in_bounds(data.base_list_off, 4, d.size())) break;
                const std::uint32_t count = rd32(d.data() + data.base_list_off);
                if (!in_bounds(data.base_list_off + 4, 6ULL * count, d.size())) break;
                for (std::uint32_t i = 0; i < count; ++i) {
                    const std::uint8_t* r = d.data() + data.base_list_off + 4 + 6 * i;
                    if (rd16(r) == ref) {
                        out = render_paint(data.base_list_off + rd32(r + 2), xf, clip, depth + 1);
                        break;
                    }
                }
                break;
            }
            case 12: {  // PaintTransform
                if (!in_bounds(off, 17, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double xx = f2dot14(d.data() + off + 5);
                const double yx = f2dot14(d.data() + off + 7);
                const double xy = f2dot14(d.data() + off + 9);
                const double yy = f2dot14(d.data() + off + 11);
                const double dx = rd16s(d.data() + off + 13) * scale;
                const double dy = rd16s(d.data() + off + 15) * scale;
                const Affine m{xx, -xy, -yx, yy, dx, -dy};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 14: {  // PaintTranslate
                if (!in_bounds(off, 9, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double dx = rd16s(d.data() + off + 5) * scale;
                const double dy = rd16s(d.data() + off + 7) * scale;
                const Affine m{1, 0, 0, 1, dx, -dy};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 16: case 20: {  // PaintScale / PaintScaleUniform
                const bool uni = fmt == 20;
                if (!in_bounds(off, uni ? 7 : 9, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double sx = f2dot14(d.data() + off + 5);
                const double sy = uni ? sx : f2dot14(d.data() + off + 7);
                const Affine m{sx, 0, 0, sy, 0, 0};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 18: case 22: {  // PaintScaleAroundCenter / UniformAroundCenter
                const bool uni = fmt == 22;
                if (!in_bounds(off, uni ? 11 : 13, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double sx = f2dot14(d.data() + off + 5);
                const double sy = uni ? sx : f2dot14(d.data() + off + 7);
                const std::size_t cpos = off + (uni ? 7 : 9);
                const double cx = rd16s(d.data() + cpos) * scale;
                const double cy = -rd16s(d.data() + cpos + 2) * scale;
                const Affine m{sx, 0, 0, sy, (1 - sx) * cx, (1 - sy) * cy};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 24: {  // PaintRotate
                if (!in_bounds(off, 7, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double a = f2dot14(d.data() + off + 5) * 3.14159265358979323846;
                const double cs = std::cos(a), sn = std::sin(a);
                const Affine m{cs, -sn, sn, cs, 0, 0};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 26: {  // PaintRotateAroundCenter
                if (!in_bounds(off, 11, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double a = f2dot14(d.data() + off + 5) * 3.14159265358979323846;
                const double cx = rd16s(d.data() + off + 7) * scale;
                const double cy = -rd16s(d.data() + off + 9) * scale;
                const double cs = std::cos(a), sn = std::sin(a);
                const Affine m{cs, -sn, sn, cs,
                               cx - (cs * cx + sn * cy), cy - (-sn * cx + cs * cy)};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 28: {  // PaintSkew
                if (!in_bounds(off, 9, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double sx = std::tan(f2dot14(d.data() + off + 5) * 3.14159265358979323846);
                const double sy = std::tan(f2dot14(d.data() + off + 7) * 3.14159265358979323846);
                const Affine m{1, -sy, -sx, 1, 0, 0};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 30: {  // PaintSkewAroundCenter
                if (!in_bounds(off, 13, d.size())) break;
                const std::uint32_t rel = rd32(d.data() + off + 1);
                const double sx = std::tan(f2dot14(d.data() + off + 5) * 3.14159265358979323846);
                const double sy = std::tan(f2dot14(d.data() + off + 7) * 3.14159265358979323846);
                const double cx = rd16s(d.data() + off + 9) * scale;
                const double cy = -rd16s(d.data() + off + 11) * scale;
                const Affine m{1, -sy, -sx, 1,
                               cx - (cx - sx * cy), cy - (-sy * cx + cy)};
                out = render_paint(child_off(rel), compose(xf, m), clip, depth + 1);
                break;
            }
            case 32: {  // PaintComposite
                if (!in_bounds(off, 10, d.size())) break;
                const std::uint8_t mode = rd8(d.data() + off + 1);
                const std::uint32_t srel = rd32(d.data() + off + 2);
                const std::uint32_t brel = rd32(d.data() + off + 6);
                if (!in_bounds(off, srel, d.size()) || !in_bounds(off, brel, d.size())) break;
                Layer backdrop = render_paint(child_off(brel), xf, clip, depth + 1);
                Layer source = render_paint(child_off(srel), xf, clip, depth + 1);
                for (std::size_t k = 0; k < out.px.size(); ++k) {
                    out.px[k] = composite_pixel(source.px[k], backdrop.px[k], mode);
                }
                break;
            }
            default:
                // Var* 格式（3/5/7/9/13/15/17/19/21/23/25/27/29/31）与其它未识别
                // 格式按规范忽略该子树；不假装成功绘制。
                break;
        }
        path.pop_back();
        return out;
    }
};

}  // namespace

Result<ColrV1> parse_colr_v1(const SfntTable& colr, const SfntTable& cpal) noexcept {
    if (!in_bounds(0, 34, colr.length) || rd16(colr.data) != 1 ||
        !in_bounds(0, 12, cpal.length)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    const std::uint16_t num_entries = rd16(cpal.data + 2);
    const std::uint16_t num_palettes = rd16(cpal.data + 4);
    const std::uint16_t num_colors = rd16(cpal.data + 6);
    const std::uint32_t colors_off = rd32(cpal.data + 8);
    if (num_palettes == 0 || !in_bounds(12, 2ULL * num_palettes, cpal.length) ||
        !in_bounds(colors_off, 4ULL * num_colors, cpal.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t pal_idx = rd16(cpal.data + 12);
    if (pal_idx >= num_palettes) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    const std::uint16_t rec_base = rd16(cpal.data + 12 + 2 * pal_idx);
    if (rec_base > num_colors || static_cast<std::uint32_t>(rec_base) + num_entries > num_colors) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    ColrV1 out;
    out.bytes.assign(colr.data, colr.data + colr.length);
    out.palette.resize(num_entries);
    for (std::uint32_t i = 0; i < num_entries; ++i) {
        const std::uint8_t* c = cpal.data + colors_off + 4 * (rec_base + i);
        out.palette[i] = {c[2], c[1], c[0], c[3]};  // BGRA → RGBA
    }
    out.base_list_off = rd32(colr.data + 14);
    out.layer_list_off = rd32(colr.data + 18);
    if (out.base_list_off == 0 || !in_bounds(out.base_list_off, 4, out.bytes.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint32_t count = rd32(out.bytes.data() + out.base_list_off);
    if (!in_bounds(out.base_list_off + 4, 6ULL * count, out.bytes.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    out.valid = true;
    return out;
}

Result<TtfGlyph> render_colr_v1(const ColrV1& data, std::uint16_t gid, double px,
                                const FontBackend& inner) noexcept {
    if (!data.valid || !(px > 0.0) || inner.units_per_em() <= 0.0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::uint32_t count = rd32(data.bytes.data() + data.base_list_off);
    std::size_t root = data.bytes.size();
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint8_t* r = data.bytes.data() + data.base_list_off + 4 + 6 * i;
        if (rd16(r) == gid) {
            root = data.base_list_off + rd32(r + 2);
            break;
        }
    }
    if (root == data.bytes.size()) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);  // 该字形无 v1 定义
    }
    Renderer r(data, inner);
    r.scale = px / inner.units_per_em();
    r.px_request = px;
    r.origin_x = -static_cast<int>(std::ceil(0.25 * px));
    r.origin_y = -static_cast<int>(std::ceil(0.25 * px));
    r.w = static_cast<std::size_t>(std::ceil(1.5 * px)) + 2;
    r.h = r.w;
    const Layer layer = r.render_paint(root, Affine{}, nullptr, 0);

    // 裁剪到非透明包围盒
    std::size_t x0 = r.w, y0 = r.h, x1 = 0, y1 = 0;
    for (std::size_t y = 0; y < r.h; ++y) {
        for (std::size_t x = 0; x < r.w; ++x) {
            if (layer.px[y * r.w + x][3] > 0.0f) {
                x0 = std::min(x0, x); y0 = std::min(y0, y);
                x1 = std::max(x1, x + 1); y1 = std::max(y1, y + 1);
            }
        }
    }
    TtfGlyph out;
    out.advance_x = static_cast<double>(inner.advance_units(gid)) * r.scale;
    if (x0 >= x1) return out;
    out.left = r.origin_x + static_cast<std::int32_t>(x0);
    out.top = r.origin_y + static_cast<std::int32_t>(y0);
    out.bitmap.resize(static_cast<std::uint32_t>(x1 - x0),
                      static_cast<std::uint32_t>(y1 - y0), 4);
    for (std::size_t y = y0; y < y1; ++y) {
        for (std::size_t x = x0; x < x1; ++x) {
            const ColorF c = layer.px[y * r.w + x];
            const auto to_u8 = [](float v) {
                return static_cast<std::uint8_t>(std::lround(clamp01(v) * 255.0));
            };
            out.bitmap.set(static_cast<std::uint32_t>(x - x0),
                           static_cast<std::uint32_t>(y - y0), 0, to_u8(c[0]));
            out.bitmap.set(static_cast<std::uint32_t>(x - x0),
                           static_cast<std::uint32_t>(y - y0), 1, to_u8(c[1]));
            out.bitmap.set(static_cast<std::uint32_t>(x - x0),
                           static_cast<std::uint32_t>(y - y0), 2, to_u8(c[2]));
            out.bitmap.set(static_cast<std::uint32_t>(x - x0),
                           static_cast<std::uint32_t>(y - y0), 3, to_u8(c[3]));
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
