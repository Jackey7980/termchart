// svg_glyph.cpp —— SVG 表最小子集解析器与光栅化
#include "src/font/parse/svg_glyph.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "src/font/parse/zlib_inflate.hpp"
#include "termchart/core/bitmap.hpp"
#include "termchart/io/xml.hpp"

namespace termchart::font::parse::detail {
namespace {

using Color = std::array<std::uint8_t, 4>;
using ColorF = std::array<float, 4>;

bool in_bounds(std::uint64_t off, std::uint64_t count, std::size_t size) noexcept {
    return off <= size && count <= size - off;
}
std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}
std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}
std::string trim(const std::string& s) {
    const std::size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    const std::size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
double to_double(const std::string& s, double def = 0.0) noexcept {
    try {
        std::size_t used = 0;
        const double v = std::stod(s, &used);
        return used > 0 ? v : def;
    } catch (...) {
        return def;
    }
}

bool parse_color(const std::string& s, Color& out) noexcept {
    std::string v = trim(s);
    if (v.empty() || v == "none" || v == "transparent") return false;
    if (v == "black") { out = {0, 0, 0, 255}; return true; }
    if (v == "white") { out = {255, 255, 255, 255}; return true; }
    if (v == "red") { out = {255, 0, 0, 255}; return true; }
    if (v == "green") { out = {0, 128, 0, 255}; return true; }
    if (v == "blue") { out = {0, 0, 255, 255}; return true; }
    if (v[0] == '#') {
        v = v.substr(1);
        if (v.size() == 3) {
            const auto h = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int r = h(v[0]), g = h(v[1]), b = h(v[2]);
            if (r < 0 || g < 0 || b < 0) return false;
            out = {static_cast<std::uint8_t>(r * 17), static_cast<std::uint8_t>(g * 17),
                   static_cast<std::uint8_t>(b * 17), 255};
            return true;
        }
        if (v.size() == 6) {
            const auto h = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            std::array<int, 6> d{};
            for (std::size_t i = 0; i < 6; ++i) {
                d[i] = h(v[i]);
                if (d[i] < 0) return false;
            }
            out = {static_cast<std::uint8_t>(d[0] * 16 + d[1]),
                   static_cast<std::uint8_t>(d[2] * 16 + d[3]),
                   static_cast<std::uint8_t>(d[4] * 16 + d[5]), 255};
            return true;
        }
    }
    return false;
}

struct Shape {
    std::vector<std::vector<Point>> contours{};
    Color fill{0, 0, 0, 255};
};

// 解析 SVG path d 属性：M/m L/l H/h V/v C/c Q/q Z/z
bool parse_path(const std::string& d, Shape& shape) noexcept {
    std::vector<Point> cur;
    Point p{0, 0}, start{0, 0};
    char cmd = 0;
    std::size_t i = 0;
    const auto skip = [&]() {
        while (i < d.size() && (std::isspace(static_cast<unsigned char>(d[i])) || d[i] == ',')) ++i;
    };
    const auto num = [&](double& out) -> bool {
        skip();
        if (i >= d.size()) return false;
        const char* begin = d.c_str() + i;
        char* end = nullptr;
        const double v = std::strtod(begin, &end);
        if (end == begin) return false;
        i = static_cast<std::size_t>(end - d.c_str());
        out = v;
        return true;
    };
    const auto flush = [&]() {
        if (cur.size() >= 2) shape.contours.push_back(cur);
        cur.clear();
    };
    while (true) {
        skip();
        if (i < d.size() && std::isalpha(static_cast<unsigned char>(d[i]))) {
            cmd = d[i++];
        } else if (cmd == 0) {
            break;
        }
        const bool rel = cmd >= 'a' && cmd <= 'z';
        const char u = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd)));
        if (u == 'Z') {
            if (!cur.empty()) {
                cur.push_back(cur.front());
                flush();
            }
            p = start;
            cmd = 0;
            continue;
        }
        if (u == 'M') {
            double x = 0, y = 0;
            if (!num(x) || !num(y)) return false;
            flush();
            p = rel ? Point{p.x + x, p.y + y} : Point{x, y};
            start = p;
            cur.push_back(p);
            cmd = rel ? 'l' : 'L';
            continue;
        }
        if (u == 'L' || u == 'H' || u == 'V') {
            double x = p.x, y = p.y;
            if (u == 'H') { if (!num(x)) return false; if (rel) x += p.x; }
            else if (u == 'V') { if (!num(y)) return false; if (rel) y += p.y; }
            else { if (!num(x) || !num(y)) return false; if (rel) { x += p.x; y += p.y; } }
            p = {x, y};
            cur.push_back(p);
            continue;
        }
        if (u == 'Q' || u == 'C') {
            const int n = (u == 'Q') ? 4 : 6;
            double v[6]{};
            for (int k = 0; k < n; ++k) {
                if (!num(v[k])) return false;
                if (rel) {
                    v[k] += (k % 2 == 0) ? p.x : p.y;
                }
            }
            const Point p0 = p;
            const Point p3 = (u == 'Q') ? Point{v[2], v[3]} : Point{v[4], v[5]};
            const int steps = 12;
            for (int s = 1; s <= steps; ++s) {
                const double t = static_cast<double>(s) / steps;
                const double mt = 1.0 - t;
                Point q;
                if (u == 'Q') {
                    q = {mt * mt * p0.x + 2 * mt * t * v[0] + t * t * p3.x,
                         mt * mt * p0.y + 2 * mt * t * v[1] + t * t * p3.y};
                } else {
                    q = {mt * mt * mt * p0.x + 3 * mt * mt * t * v[0] +
                             3 * mt * t * t * v[2] + t * t * t * p3.x,
                         mt * mt * mt * p0.y + 3 * mt * mt * t * v[1] +
                             3 * mt * t * t * v[3] + t * t * t * p3.y};
                }
                cur.push_back(q);
            }
            p = p3;
            continue;
        }
        return false;
    }
    flush();
    return !shape.contours.empty();
}

void add_ellipse(Shape& shape, double cx, double cy, double rx, double ry) noexcept {
    if (rx <= 0.0 || ry <= 0.0) return;
    std::vector<Point> pts;
    constexpr int kN = 32;
    for (int i = 0; i < kN; ++i) {
        const double a = 2.0 * 3.14159265358979323846 * i / kN;
        pts.push_back({cx + rx * std::cos(a), cy + ry * std::sin(a)});
    }
    pts.push_back(pts.front());
    shape.contours.push_back(std::move(pts));
}

// 深度优先遍历 XML DOM：提取 viewBox 与基本形状；语义与原标签扫描器一致。
bool collect_svg_node(const io::XmlNode& node, std::vector<Shape>& shapes,
                      double& vx, double& vy, double& vw, double& vh) noexcept {
    if (node.name == "svg") {
        const std::string* vb = node.attribute("viewBox");
        if (vb != nullptr && !vb->empty()) {
            std::size_t k = 0;
            const auto next = [&](double& out) -> bool {
                while (k < vb->size() && (std::isspace(static_cast<unsigned char>((*vb)[k])) ||
                                          (*vb)[k] == ',')) {
                    ++k;
                }
                if (k >= vb->size()) return false;
                const char* b = vb->c_str() + k;
                char* e = nullptr;
                const double v = std::strtod(b, &e);
                if (e == b) return false;
                k = static_cast<std::size_t>(e - vb->c_str());
                out = v;
                return true;
            };
            if (!next(vx) || !next(vy) || !next(vw) || !next(vh) || vw <= 0 || vh <= 0) {
                return false;
            }
        }
    } else if (node.name == "path") {
        Shape s;
        const std::string* fill = node.attribute("fill");
        const std::string* d = node.attribute("d");
        if (fill == nullptr || d == nullptr) return false;
        if (!parse_color(*fill, s.fill)) return false;
        if (!parse_path(*d, s)) return false;
        shapes.push_back(std::move(s));
    } else if (node.name == "rect") {
        Shape s;
        const std::string* fill = node.attribute("fill");
        if (fill == nullptr || !parse_color(*fill, s.fill)) return false;
        const auto num = [&node](std::string_view key) {
            const std::string* v = node.attribute(key);
            return v != nullptr ? to_double(*v) : 0.0;
        };
        const double x = num("x"), y = num("y"), w = num("width"), h = num("height");
        if (w <= 0 || h <= 0) return false;
        s.contours.push_back({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {x, y}});
        shapes.push_back(std::move(s));
    } else if (node.name == "circle" || node.name == "ellipse") {
        Shape s;
        const std::string* fill = node.attribute("fill");
        if (fill == nullptr || !parse_color(*fill, s.fill)) return false;
        const auto num = [&node](std::string_view key) {
            const std::string* v = node.attribute(key);
            return v != nullptr ? to_double(*v) : 0.0;
        };
        const double cx = num("cx"), cy = num("cy");
        const double r = num("r");
        const double rx = node.name == "circle" ? r : num("rx");
        const double ry = node.name == "circle" ? r : num("ry");
        add_ellipse(s, cx, cy, rx, ry);
        if (s.contours.empty()) return false;
        shapes.push_back(std::move(s));
    } else if (node.name == "script" || node.name == "style" || node.name == "image" ||
               node.name == "use") {
        return false;  // 超出子集，明确拒绝
    }
    for (const io::XmlNode& child : node.children) {
        if (!collect_svg_node(child, shapes, vx, vy, vw, vh)) return false;
    }
    return true;
}

// 递归查找 id 属性等于 id 的元素（规范要求每个字形为 id="glyph<gid>"）。
const io::XmlNode* find_glyph_element(const io::XmlNode& node, const std::string& id) {
    const std::string* v = node.attribute("id");
    if (v != nullptr && *v == id) return &node;
    for (const io::XmlNode& child : node.children) {
        const io::XmlNode* found = find_glyph_element(child, id);
        if (found != nullptr) return found;
    }
    return nullptr;
}

// 解析 SVG 文档（由共享 io/xml 得到 DOM，再做形状子集解释）；
// 文档含 id="glyph<gid>" 元素时只渲染该元素，否则渲染整份文档（兼容无 id 文档）。
bool parse_svg_doc(const std::string& doc, std::uint16_t gid, std::vector<Shape>& shapes,
                   double& vx, double& vy, double& vw, double& vh) noexcept {
    vx = vy = 0.0;
    vw = vh = 0.0;
    auto root = io::parse_xml(doc);
    if (!root) return false;
    const std::string want = "glyph" + std::to_string(gid);
    const io::XmlNode* glyph_node = find_glyph_element(*root, want);
    if (root->name == "svg") {
        const std::string* vb = root->attribute("viewBox");
        if (vb != nullptr && !vb->empty()) {
            std::size_t k = 0;
            const auto next = [&](double& out) -> bool {
                while (k < vb->size() && (std::isspace(static_cast<unsigned char>((*vb)[k])) ||
                                          (*vb)[k] == ',')) {
                    ++k;
                }
                if (k >= vb->size()) return false;
                const char* b = vb->c_str() + k;
                char* e = nullptr;
                const double v = std::strtod(b, &e);
                if (e == b) return false;
                k = static_cast<std::size_t>(e - vb->c_str());
                out = v;
                return true;
            };
            if (!next(vx) || !next(vy) || !next(vw) || !next(vh) || vw <= 0 || vh <= 0) {
                vx = vy = vw = vh = 0.0;
            }
        }
    }
    const io::XmlNode& content = glyph_node != nullptr ? *glyph_node : *root;
    if (!collect_svg_node(content, shapes, vx, vy, vw, vh)) return false;
    return !shapes.empty();
}

void blit(ColorF src, ColorF& dst) noexcept {
    const float sa = src[3], da = dst[3];
    const float ao = sa + da * (1.0f - sa);
    if (ao <= 0.0f) {
        dst = {0, 0, 0, 0};
        return;
    }
    for (std::size_t k = 0; k < 3; ++k) {
        dst[k] = (src[k] * sa + dst[k] * da * (1.0f - sa)) / ao;
    }
    dst[3] = ao;
}

}  // namespace

Result<SvgGlyphs> parse_svg_table(const SfntTable& svg) noexcept {
    // 规范表头（10 字节）：uint16 version / uint32 offsetToSVGDocIndex / uint32 reserved。
    if (!in_bounds(0, 10, svg.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (rd16(svg.data) != 0) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    const std::uint32_t index_off = rd32(svg.data + 2);
    const std::uint32_t reserved = rd32(svg.data + 6);
    if (reserved != 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    if (!in_bounds(index_off, 2, svg.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t count = rd16(svg.data + index_off);
    if (!in_bounds(static_cast<std::uint64_t>(index_off) + 2, 12ULL * count, svg.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    SvgGlyphs out;
    out.bytes.assign(svg.data, svg.data + svg.length);
    out.ranges.reserve(count);
    std::uint32_t prev_last = 0;
    bool has_prev = false;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint8_t* p = svg.data + index_off + 2 + 12 * i;
        SvgGlyphs::Range r{rd16(p), rd16(p + 2), rd32(p + 4), rd32(p + 8)};
        if (r.last < r.first) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        if (has_prev && r.first <= prev_last) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);  // 须升序且不重叠
        }
        const std::uint64_t abs = static_cast<std::uint64_t>(index_off) + r.offset;
        if (!in_bounds(abs, r.length, svg.length)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        r.offset = static_cast<std::uint32_t>(abs);
        prev_last = r.last;
        has_prev = true;
        out.ranges.push_back(r);
    }
    out.valid = true;
    return out;
}

Result<std::string> decode_svg_document(const std::uint8_t* data, std::size_t size) noexcept {
    if (data == nullptr && size != 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    if (size >= 2 && data[0] == 0x1F && data[1] == 0x8B) {
        auto inflated = gzip_inflate(data, size, 64ull * 1024ull * 1024ull);
        if (!inflated) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        return std::string(reinterpret_cast<const char*>(inflated->data()), inflated->size());
    }
    return std::string(reinterpret_cast<const char*>(data), size);
}

std::vector<std::uint8_t> build_svg_table(const std::vector<SvgDocRecord>& records) {
    std::vector<std::uint8_t> out;
    // header: version=0, indexOff=10, reserved=0
    out.push_back(0);
    out.push_back(0);
    const auto put32 = [&out](std::uint32_t v) {
        out.push_back(static_cast<std::uint8_t>(v >> 24));
        out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
        out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
        out.push_back(static_cast<std::uint8_t>(v & 0xFF));
    };
    const auto put16 = [&out](std::uint16_t v) {
        out.push_back(static_cast<std::uint8_t>(v >> 8));
        out.push_back(static_cast<std::uint8_t>(v & 0xFF));
    };
    put32(10);
    put32(0);
    if (records.size() > 0xFFFFu) return {};
    put16(static_cast<std::uint16_t>(records.size()));
    const std::uint64_t docs_base = 10u + 2u + 12ull * records.size();
    std::uint64_t cursor = 0;
    std::uint32_t prev_last = 0;
    for (const SvgDocRecord& r : records) {
        if (r.last < r.first) return {};
        if (cursor != 0 && r.first <= prev_last) return {};  // 须升序且不重叠
        put16(r.first);
        put16(r.last);
        // 偏移相对 index 起点（10）
        put32(static_cast<std::uint32_t>(2u + 12ull * records.size() + cursor));
        put32(static_cast<std::uint32_t>(r.doc.size()));
        prev_last = r.last;
        cursor += r.doc.size();
    }
    (void)docs_base;
    for (const SvgDocRecord& r : records) {
        out.insert(out.end(), r.doc.begin(), r.doc.end());
    }
    return out;
}

Result<TtfGlyph> render_svg_glyph(const SvgGlyphs& data, std::uint16_t gid, double px,
                                  const FontBackend& inner) noexcept {
    if (!data.valid || !(px > 0.0) || inner.units_per_em() <= 0.0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const SvgGlyphs::Range* found = nullptr;
    for (const auto& r : data.ranges) {
        if (gid >= r.first && gid <= r.last) {
            found = &r;
            break;
        }
    }
    if (found == nullptr) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (static_cast<std::size_t>(found->offset) + found->length > data.bytes.size()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    auto doc_res = decode_svg_document(data.bytes.data() + found->offset, found->length);
    if (!doc_res) return Unexpected<ErrorCode>(doc_res.error());
    std::vector<Shape> shapes;
    double vx = 0, vy = 0, vw = 0, vh = 0;
    if (!parse_svg_doc(*doc_res, gid, shapes, vx, vy, vw, vh)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (vw <= 0 || vh <= 0) {
        vw = vh = inner.units_per_em();
    }
    const double scale = px / vh;
    const std::size_t w = static_cast<std::size_t>(px + 0.5);
    const std::size_t h = w;
    if (w == 0 || w > 4096) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    std::vector<ColorF> canvas(w * h, ColorF{0, 0, 0, 0});

    for (const Shape& shape : shapes) {
        struct Edge { double x0, y0, x1, y1; int dir; };
        std::vector<Edge> edges;
        for (const auto& contour : shape.contours) {
            for (std::size_t i = 0; i < contour.size(); ++i) {
                const Point& a = contour[i];
                const Point& b = contour[(i + 1) % contour.size()];
                const double x0 = (a.x - vx) * scale;
                const double y0 = (a.y - vy) * scale;
                const double x1 = (b.x - vx) * scale;
                const double y1 = (b.y - vy) * scale;
                if (y0 != y1) edges.push_back({x0, y0, x1, y1, y1 > y0 ? 1 : -1});
            }
        }
        if (edges.empty()) continue;
        const ColorF fill{shape.fill[0] / 255.0f, shape.fill[1] / 255.0f,
                          shape.fill[2] / 255.0f, shape.fill[3] / 255.0f};
        for (std::size_t py = 0; py < h; ++py) {
            for (std::size_t pxx = 0; pxx < w; ++pxx) {
                int inside = 0;
                for (int sy = 0; sy < 4; ++sy) {
                    for (int sx = 0; sx < 4; ++sx) {
                        const double qy = static_cast<double>(py) + (sy + 0.5) / 4.0;
                        const double qx = static_cast<double>(pxx) + (sx + 0.5) / 4.0;
                        int winding = 0;
                        for (const Edge& e : edges) {
                            if ((e.y0 <= qy) == (e.y1 <= qy)) continue;
                            const double xc = e.x0 + (e.x1 - e.x0) * (qy - e.y0) / (e.y1 - e.y0);
                            if (xc > qx) winding += e.dir;
                        }
                        if (winding != 0) ++inside;
                    }
                }
                if (inside > 0) {
                    ColorF c = fill;
                    c[3] *= static_cast<float>(inside) / 16.0f;
                    blit(c, canvas[py * w + pxx]);
                }
            }
        }
    }

    TtfGlyph out;
    out.advance_x = static_cast<double>(inner.advance_units(gid)) * px / inner.units_per_em();
    out.left = 0;
    out.top = 0;
    out.bitmap.resize(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), 4);
    for (std::size_t y = 0; y < h; ++y) {
        for (std::size_t x = 0; x < w; ++x) {
            const ColorF c = canvas[y * w + x];
            const auto u8 = [](float v) {
                return static_cast<std::uint8_t>(
                    std::lround(std::clamp(static_cast<double>(v), 0.0, 1.0) * 255.0));
            };
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 0, u8(c[0]));
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 1, u8(c[1]));
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 2, u8(c[2]));
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 3, u8(c[3]));
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
