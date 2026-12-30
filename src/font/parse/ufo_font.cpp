// ufo_font.cpp —— UFO 目录字体后端实现（P4 批 6）
#include "src/font/parse/ufo_font.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string_view>
#include <utility>

#include "src/font/parse/glyph_rasterizer.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/io/xml.hpp"

namespace termchart::font::parse::detail {
namespace {

namespace fs = std::filesystem;

// --- GLIF 原始模型（解析阶段，坐标为 y 向上的字体单位） ---

enum class PointType : std::uint8_t { OffCurve, Move, Line, Curve, QCurve };

struct RawPoint {
    double x = 0.0;
    double y = 0.0;
    PointType type = PointType::OffCurve;
};

struct RawComponent {
    std::string base{};
    // UFO 变换：x' = xx*x + yx*y + dx；y' = xy*x + yy*y + dy（FontTools 约定）
    double xx = 1.0;
    double xy = 0.0;
    double yx = 0.0;
    double yy = 1.0;
    double dx = 0.0;
    double dy = 0.0;
};

struct RawGlyph {
    std::vector<std::vector<RawPoint>> contours{};
    std::vector<RawComponent> components{};
    std::vector<char32_t> unicodes{};
    double advance = 0.0;
};

// --- 基础读文件与数值/属性工具 ---

[[nodiscard]] bool is_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

[[nodiscard]] std::string_view trim(std::string_view s) noexcept {
    while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
    while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
    return s;
}

[[nodiscard]] bool parse_double(std::string_view raw, double& out) noexcept {
    const std::string_view s = trim(raw);
    if (s.empty()) return false;
    std::string tmp(s);
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(tmp.c_str(), &end);
    if (end != tmp.c_str() + tmp.size() || errno == ERANGE || !std::isfinite(v)) return false;
    out = v;
    return true;
}

[[nodiscard]] bool read_text_file(const fs::path& path, std::string& out) noexcept {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    if (in.bad()) return false;
    out = ss.str();
    return true;
}

[[nodiscard]] Result<io::XmlNode> load_xml_file(const fs::path& path) noexcept {
    std::string text;
    if (!read_text_file(path, text)) return Unexpected<ErrorCode>(ErrorCode::IoError);
    return io::parse_xml(text);
}

// --- plist 只读访问（key/value 成对子元素） ---

[[nodiscard]] const io::XmlNode* plist_dict(const io::XmlNode& root) noexcept {
    if (root.name == "dict") return &root;
    if (root.name == "plist") return root.child("dict");
    return nullptr;
}

[[nodiscard]] const io::XmlNode* dict_get(const io::XmlNode& dict, std::string_view key) noexcept {
    const std::vector<io::XmlNode>& ch = dict.children;
    for (std::size_t i = 0; i < ch.size(); ++i) {
        if (ch[i].name == "key" && ch[i].text == key && i + 1 < ch.size()) return &ch[i + 1];
    }
    return nullptr;
}

[[nodiscard]] bool dict_number(const io::XmlNode& dict, std::string_view key, double& out) noexcept {
    const io::XmlNode* v = dict_get(dict, key);
    if (v == nullptr || (v->name != "integer" && v->name != "real")) return false;
    return parse_double(v->text, out);
}

[[nodiscard]] bool dict_string(const io::XmlNode& dict, std::string_view key,
                               std::string& out) {
    const io::XmlNode* v = dict_get(dict, key);
    if (v == nullptr || v->name != "string") return false;
    out = v->text;
    return true;
}

[[nodiscard]] Result<std::vector<std::pair<std::string, std::string>>> string_dict_entries(
    const io::XmlNode& dict) {
    std::vector<std::pair<std::string, std::string>> out;
    const std::vector<io::XmlNode>& ch = dict.children;
    if (ch.size() % 2 != 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    out.reserve(ch.size() / 2);
    for (std::size_t i = 0; i < ch.size(); i += 2) {
        if (ch[i].name != "key" || ch[i + 1].name != "string") {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        out.emplace_back(ch[i].text, ch[i + 1].text);
    }
    return out;
}

// --- GLIF 解析 ---

[[nodiscard]] bool parse_point(const io::XmlNode& node, RawPoint& out) noexcept {
    const std::string* x = node.attribute("x");
    const std::string* y = node.attribute("y");
    if (x == nullptr || y == nullptr) return false;
    if (!parse_double(*x, out.x) || !parse_double(*y, out.y)) return false;
    const std::string* t = node.attribute("type");
    if (t == nullptr) {
        out.type = PointType::OffCurve;
        return true;
    }
    if (*t == "offcurve") {
        out.type = PointType::OffCurve;
    } else if (*t == "move") {
        out.type = PointType::Move;
    } else if (*t == "line") {
        out.type = PointType::Line;
    } else if (*t == "curve") {
        out.type = PointType::Curve;
    } else if (*t == "qcurve") {
        out.type = PointType::QCurve;
    } else {
        return false;
    }
    return true;
}

[[nodiscard]] bool parse_unicode_hex(std::string_view hex, char32_t& out) noexcept {
    if (hex.empty() || hex.size() > 6) return false;
    char32_t cp = 0;
    for (const char c : hex) {
        char32_t d = 0;
        if (c >= '0' && c <= '9') {
            d = static_cast<char32_t>(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            d = static_cast<char32_t>(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            d = static_cast<char32_t>(c - 'A' + 10);
        } else {
            return false;
        }
        cp = (cp << 4) | d;
    }
    if (cp > 0x10FFFFu) return false;
    out = cp;
    return true;
}

[[nodiscard]] ErrorCode parse_contour_element(const io::XmlNode& element, RawGlyph& out) {
    std::vector<RawPoint> pts;
    for (const io::XmlNode& p : element.children) {
        if (p.name != "point") continue;
        RawPoint rp;
        if (!parse_point(p, rp)) return ErrorCode::ParseError;
        pts.push_back(rp);
    }
    if (!pts.empty()) out.contours.push_back(std::move(pts));
    return ErrorCode::Ok;
}

[[nodiscard]] ErrorCode parse_component_element(const io::XmlNode& element, RawGlyph& out) {
    const std::string* base = element.attribute("base");
    if (base == nullptr || base->empty()) return ErrorCode::ParseError;
    RawComponent comp;
    comp.base = *base;
    const auto num = [&element](std::string_view key, double def, double& dst) -> bool {
        const std::string* v = element.attribute(key);
        if (v == nullptr) {
            dst = def;
            return true;
        }
        return parse_double(*v, dst);
    };
    if (!num("xScale", 1.0, comp.xx) || !num("xyScale", 0.0, comp.xy) ||
        !num("yxScale", 0.0, comp.yx) || !num("yScale", 1.0, comp.yy) ||
        !num("xOffset", 0.0, comp.dx) || !num("yOffset", 0.0, comp.dy)) {
        return ErrorCode::ParseError;
    }
    out.components.push_back(std::move(comp));
    return ErrorCode::Ok;
}

[[nodiscard]] ErrorCode parse_glif(const io::XmlNode& root, RawGlyph& out) {
    if (root.name != "glyph") return ErrorCode::ParseError;
    for (const io::XmlNode& child : root.children) {
        if (child.name == "advance") {
            const std::string* w = child.attribute("width");
            if (w != nullptr) {
                double v = 0.0;
                if (!parse_double(*w, v) || v < 0.0) return ErrorCode::ParseError;
                out.advance = v;
            }
        } else if (child.name == "unicode") {
            const std::string* hex = child.attribute("hex");
            char32_t cp = 0;
            if (hex == nullptr || !parse_unicode_hex(*hex, cp)) return ErrorCode::ParseError;
            out.unicodes.push_back(cp);
        } else if (child.name == "outline") {
            // GLIF format 2：contour/component 嵌在 <outline> 里
            for (const io::XmlNode& item : child.children) {
                if (item.name == "contour") {
                    const ErrorCode e = parse_contour_element(item, out);
                    if (e != ErrorCode::Ok) return e;
                } else if (item.name == "component") {
                    const ErrorCode e = parse_component_element(item, out);
                    if (e != ErrorCode::Ok) return e;
                }
            }
        } else if (child.name == "contour") {
            // GLIF format 1：contour/component 直接位于 <glyph> 下
            const ErrorCode e = parse_contour_element(child, out);
            if (e != ErrorCode::Ok) return e;
        } else if (child.name == "component") {
            const ErrorCode e = parse_component_element(child, out);
            if (e != ErrorCode::Ok) return e;
        }
        // lib / note / image / anchor 等元素不影响轮廓，忽略
    }
    return ErrorCode::Ok;
}

// --- GLIF 点序列 → 折线 ---

constexpr int kFlattenDepth = 8;

void flatten_cubic_rec(std::vector<Point>& out, const Point& p0, const Point& c0, const Point& c1,
                       const Point& p3, int depth) {
    if (depth == 0) {
        out.emplace_back(p3.x, p3.y);
        return;
    }
    const Point p01 = (p0 + c0) * 0.5;
    const Point p12 = (c0 + c1) * 0.5;
    const Point p23 = (c1 + p3) * 0.5;
    const Point p012 = (p01 + p12) * 0.5;
    const Point p123 = (p12 + p23) * 0.5;
    const Point mid = (p012 + p123) * 0.5;
    flatten_cubic_rec(out, p0, p01, p012, mid, depth - 1);
    flatten_cubic_rec(out, mid, p123, p23, p3, depth - 1);
}

void flatten_quad_rec(std::vector<Point>& out, const Point& p0, const Point& c, const Point& p1,
                      int depth) {
    if (depth == 0) {
        out.emplace_back(p1.x, p1.y);
        return;
    }
    const Point q0 = (p0 + c) * 0.5;
    const Point q1 = (c + p1) * 0.5;
    const Point mid = (q0 + q1) * 0.5;
    flatten_quad_rec(out, p0, q0, mid, depth - 1);
    flatten_quad_rec(out, mid, q1, p1, depth - 1);
}

// 二次样条：连续 offcurve 之间用隐式中点作为 oncurve，最后接到 end。
void flatten_quad_chain(std::vector<Point>& out, const Point& start,
                        const std::vector<RawPoint>& ctrl, const Point& end) {
    if (ctrl.empty()) {
        out.emplace_back(end.x, end.y);
        return;
    }
    Point cur = start;
    for (std::size_t i = 0; i < ctrl.size(); ++i) {
        const Point control(ctrl[i].x, ctrl[i].y);
        Point next = end;
        if (i + 1 < ctrl.size()) {
            next = Point{(ctrl[i].x + ctrl[i + 1].x) * 0.5, (ctrl[i].y + ctrl[i + 1].y) * 0.5};
        }
        flatten_quad_rec(out, cur, control, next, kFlattenDepth);
        cur = next;
    }
}

[[nodiscard]] ErrorCode emit_contour(const std::vector<RawPoint>& raw, std::vector<Point>& poly) {
    if (raw.empty()) return ErrorCode::Ok;
    std::vector<RawPoint> pts = raw;
    if (pts.front().type == PointType::OffCurve) {
        // GLIF format 1 风格：首点为 offcurve 时从首个 oncurve 起算（闭合尾段用剩余 offcurve）
        std::size_t k = 0;
        while (k < pts.size() && pts[k].type == PointType::OffCurve) ++k;
        if (k == pts.size()) return ErrorCode::ParseError;  // 全是控制点，无法确定起点
        std::rotate(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(k), pts.end());
    }
    poly.clear();
    const Point start(pts.front().x, pts.front().y);
    poly.push_back(start);
    Point cur = start;
    std::vector<RawPoint> pending;
    bool has_qcurve = pts.front().type == PointType::QCurve;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        const RawPoint& p = pts[i];
        if (p.type == PointType::OffCurve) {
            pending.push_back(p);
            continue;
        }
        switch (p.type) {
            case PointType::Line:
                if (!pending.empty()) return ErrorCode::ParseError;
                poly.emplace_back(p.x, p.y);
                break;
            case PointType::Curve:
                if (pending.size() != 2) return ErrorCode::ParseError;
                flatten_cubic_rec(poly, cur, Point(pending[0].x, pending[0].y),
                                  Point(pending[1].x, pending[1].y), Point(p.x, p.y), kFlattenDepth);
                break;
            case PointType::QCurve:
                has_qcurve = true;
                flatten_quad_chain(poly, cur, pending, Point(p.x, p.y));
                break;
            case PointType::Move:
                return ErrorCode::ParseError;  // 上一层已按 move 切分
            case PointType::OffCurve:
                break;
        }
        cur = Point(p.x, p.y);
        pending.clear();
    }
    if (!pending.empty()) {
        if (has_qcurve) {
            flatten_quad_chain(poly, cur, pending, start);
        } else {
            if (pending.size() != 2) return ErrorCode::ParseError;
            flatten_cubic_rec(poly, cur, Point(pending[0].x, pending[0].y),
                              Point(pending[1].x, pending[1].y), start, kFlattenDepth);
        }
    }
    return ErrorCode::Ok;
}

[[nodiscard]] ErrorCode flatten_contours(const std::vector<std::vector<RawPoint>>& raw_contours,
                                         std::vector<std::vector<Point>>& out) {
    for (const std::vector<RawPoint>& raw : raw_contours) {
        std::vector<RawPoint> sub;
        const auto flush = [&]() -> ErrorCode {
            if (sub.empty()) return ErrorCode::Ok;
            std::vector<Point> poly;
            const ErrorCode e = emit_contour(sub, poly);
            sub.clear();
            if (e != ErrorCode::Ok) return e;
            if (poly.size() >= 2) out.push_back(std::move(poly));
            return ErrorCode::Ok;
        };
        for (const RawPoint& p : raw) {
            if (p.type == PointType::Move && !sub.empty()) {
                const ErrorCode e = flush();
                if (e != ErrorCode::Ok) return e;
            }
            sub.push_back(p);
        }
        const ErrorCode e = flush();
        if (e != ErrorCode::Ok) return e;
    }
    return ErrorCode::Ok;
}

// --- component 递归展开 ---

// --- GLIF 点序列 → 保留曲线的轮廓（y 向上） ---

void push_quad_chain_curve(CurveContour& out, const std::vector<RawPoint>& ctrl, const Point& end) {
    if (ctrl.empty()) {
        CurveSegment s;
        s.kind = CurveSegmentKind::Line;
        s.x = end.x;
        s.y = end.y;
        out.segments.push_back(s);
        return;
    }
    for (std::size_t i = 0; i < ctrl.size(); ++i) {
        Point next = end;
        if (i + 1 < ctrl.size()) {
            next = Point{(ctrl[i].x + ctrl[i + 1].x) * 0.5, (ctrl[i].y + ctrl[i + 1].y) * 0.5};
        }
        CurveSegment s;
        s.kind = CurveSegmentKind::Quadratic;
        s.x1 = ctrl[i].x;
        s.y1 = ctrl[i].y;
        s.x = next.x;
        s.y = next.y;
        out.segments.push_back(s);
    }
}

[[nodiscard]] ErrorCode emit_curve_contour(const std::vector<RawPoint>& raw, CurveContour& out) {
    if (raw.empty()) return ErrorCode::Ok;
    std::vector<RawPoint> pts = raw;
    if (pts.front().type == PointType::OffCurve) {
        std::size_t k = 0;
        while (k < pts.size() && pts[k].type == PointType::OffCurve) ++k;
        if (k == pts.size()) return ErrorCode::ParseError;
        std::rotate(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(k), pts.end());
    }
    out = CurveContour{};
    const Point start(pts.front().x, pts.front().y);
    {
        CurveSegment move;
        move.kind = CurveSegmentKind::Move;
        move.x = start.x;
        move.y = start.y;
        out.segments.push_back(move);
    }
    Point cur = start;
    std::vector<RawPoint> pending;
    bool has_qcurve = pts.front().type == PointType::QCurve;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        const RawPoint& p = pts[i];
        if (p.type == PointType::OffCurve) {
            pending.push_back(p);
            continue;
        }
        switch (p.type) {
            case PointType::Line: {
                if (!pending.empty()) return ErrorCode::ParseError;
                CurveSegment s;
                s.kind = CurveSegmentKind::Line;
                s.x = p.x;
                s.y = p.y;
                out.segments.push_back(s);
                break;
            }
            case PointType::Curve: {
                if (pending.size() != 2) return ErrorCode::ParseError;
                CurveSegment s;
                s.kind = CurveSegmentKind::Cubic;
                s.x1 = pending[0].x;
                s.y1 = pending[0].y;
                s.x2 = pending[1].x;
                s.y2 = pending[1].y;
                s.x = p.x;
                s.y = p.y;
                out.segments.push_back(s);
                break;
            }
            case PointType::QCurve:
                has_qcurve = true;
                push_quad_chain_curve(out, pending, Point(p.x, p.y));
                break;
            case PointType::Move:
                return ErrorCode::ParseError;
            case PointType::OffCurve:
                break;
        }
        cur = Point(p.x, p.y);
        pending.clear();
    }
    if (!pending.empty()) {
        if (has_qcurve) {
            push_quad_chain_curve(out, pending, start);
        } else {
            if (pending.size() != 2) return ErrorCode::ParseError;
            CurveSegment s;
            s.kind = CurveSegmentKind::Cubic;
            s.x1 = pending[0].x;
            s.y1 = pending[0].y;
            s.x2 = pending[1].x;
            s.y2 = pending[1].y;
            s.x = start.x;
            s.y = start.y;
            out.segments.push_back(s);
        }
    }
    // 尾段接回起点后闭合。
    CurveSegment close;
    close.kind = CurveSegmentKind::Close;
    out.segments.push_back(close);
    (void)cur;
    return ErrorCode::Ok;
}

struct CurveResolver {
    const std::vector<RawGlyph>* glyphs = nullptr;
    const std::unordered_map<std::string, std::uint16_t>* name_to_gid = nullptr;
    std::vector<GlyphCurve>* resolved = nullptr;
    std::vector<std::uint8_t>* state = nullptr;

    [[nodiscard]] static Point tx(const RawComponent& c, double x, double y) noexcept {
        return Point{c.xx * x + c.yx * y + c.dx, c.xy * x + c.yy * y + c.dy};
    }

    [[nodiscard]] ErrorCode resolve(std::uint16_t gid, int depth) const {
        std::uint8_t& st = (*state)[gid];
        if (st == 2) return ErrorCode::Ok;
        if (st == 1 || depth > 16) return ErrorCode::ParseError;
        st = 1;
        GlyphCurve& out = (*resolved)[gid];
        out.contours.clear();
        const RawGlyph& g = (*glyphs)[gid];
        for (const std::vector<RawPoint>& contour : g.contours) {
            CurveContour cc;
            const ErrorCode e = emit_curve_contour(contour, cc);
            if (e != ErrorCode::Ok) return e;
            if (!cc.segments.empty()) out.contours.push_back(std::move(cc));
        }
        for (const RawComponent& comp : g.components) {
            const auto it = name_to_gid->find(comp.base);
            if (it == name_to_gid->end()) return ErrorCode::ParseError;
            const ErrorCode e = resolve(it->second, depth + 1);
            if (e != ErrorCode::Ok) return e;
            for (const CurveContour& base : (*resolved)[it->second].contours) {
                CurveContour moved;
                for (const CurveSegment& s : base.segments) {
                    CurveSegment t = s;
                    if (s.kind == CurveSegmentKind::Quadratic) {
                        const Point p = tx(comp, s.x1, s.y1);
                        t.x1 = p.x;
                        t.y1 = p.y;
                    } else if (s.kind == CurveSegmentKind::Cubic) {
                        const Point p1 = tx(comp, s.x1, s.y1);
                        const Point p2 = tx(comp, s.x2, s.y2);
                        t.x1 = p1.x;
                        t.y1 = p1.y;
                        t.x2 = p2.x;
                        t.y2 = p2.y;
                    }
                    if (s.kind != CurveSegmentKind::Close) {
                        const Point e = tx(comp, s.x, s.y);
                        t.x = e.x;
                        t.y = e.y;
                    }
                    moved.segments.push_back(t);
                }
                out.contours.push_back(std::move(moved));
            }
        }
        st = 2;
        return ErrorCode::Ok;
    }
};

struct Resolver {
    const std::vector<RawGlyph>* glyphs = nullptr;
    const std::unordered_map<std::string, std::uint16_t>* name_to_gid = nullptr;
    std::vector<std::vector<std::vector<Point>>>* resolved = nullptr;  // y 向上、字体单位
    std::vector<std::uint8_t>* state = nullptr;                        // 0 未访问 / 1 解析中 / 2 完成

    [[nodiscard]] ErrorCode resolve(std::uint16_t gid, int depth) const {
        std::uint8_t& st = (*state)[gid];
        if (st == 2) return ErrorCode::Ok;
        if (st == 1 || depth > 16) return ErrorCode::ParseError;  // 组件环或嵌套过深
        st = 1;
        std::vector<std::vector<Point>>& out = (*resolved)[gid];
        out.clear();
        const RawGlyph& g = (*glyphs)[gid];
        ErrorCode e = flatten_contours(g.contours, out);
        if (e != ErrorCode::Ok) return e;
        for (const RawComponent& comp : g.components) {
            const auto it = name_to_gid->find(comp.base);
            if (it == name_to_gid->end()) return ErrorCode::ParseError;  // 悬空 component
            e = resolve(it->second, depth + 1);
            if (e != ErrorCode::Ok) return e;
            for (const std::vector<Point>& base_contour : (*resolved)[it->second]) {
                std::vector<Point> moved;
                moved.reserve(base_contour.size());
                for (const Point& p : base_contour) {
                    moved.emplace_back(comp.xx * p.x + comp.yx * p.y + comp.dx,
                                       comp.xy * p.x + comp.yy * p.y + comp.dy);
                }
                out.push_back(std::move(moved));
            }
        }
        st = 2;
        return ErrorCode::Ok;
    }
};

}  // namespace

UfoBackend::UfoBackend(const std::filesystem::path& directory) noexcept {
    build(directory);
    if (error_ == ErrorCode::Ok) {
        valid_ = true;
        identity_ = next_backend_identity();
    }
}

void UfoBackend::build(const std::filesystem::path& directory) noexcept {
    error_ = ErrorCode::Ok;
    std::error_code ec;
    if (!fs::is_directory(directory, ec) || ec) {
        error_ = ErrorCode::IoError;
        return;
    }

    // 1) metainfo.plist：判定是否为 UFO 及格式版本
    const fs::path meta_path = directory / "metainfo.plist";
    if (!fs::exists(meta_path, ec) || ec) {
        error_ = ec ? ErrorCode::IoError : ErrorCode::Unsupported;
        return;
    }
    auto meta = load_xml_file(meta_path);
    if (!meta) {
        error_ = meta.error();
        return;
    }
    const io::XmlNode* meta_dict = plist_dict(*meta);
    if (meta_dict == nullptr) {
        error_ = ErrorCode::ParseError;
        return;
    }
    double version = 0.0;
    if (!dict_number(*meta_dict, "formatVersion", version)) {
        error_ = ErrorCode::ParseError;
        return;
    }
    if (version != 1.0 && version != 2.0 && version != 3.0) {
        error_ = ErrorCode::Unsupported;
        return;
    }

    // 2) fontinfo.plist（可选）：upem / 升降部 / 家族名
    const fs::path info_path = directory / "fontinfo.plist";
    if (fs::exists(info_path, ec) && !ec) {
        auto info = load_xml_file(info_path);
        if (!info) {
            error_ = info.error();
            return;
        }
        const io::XmlNode* fd = plist_dict(*info);
        if (fd == nullptr) {
            error_ = ErrorCode::ParseError;
            return;
        }
        double n = 0.0;
        if (dict_number(*fd, "unitsPerEm", n)) {
            if (n <= 0.0) {
                error_ = ErrorCode::ParseError;
                return;
            }
            upem_ = n;
        }
        if (dict_number(*fd, "ascender", n)) ascender_ = n;
        if (dict_number(*fd, "descender", n)) descender_ = n;
        std::string fam;
        if (dict_string(*fd, "familyName", fam)) family_ = fam;
    }

    // 3) glyphs/contents.plist：字形名 → .glif 文件名
    const fs::path contents_path = directory / "glyphs" / "contents.plist";
    if (!fs::exists(contents_path, ec) || ec) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto contents = load_xml_file(contents_path);
    if (!contents) {
        error_ = contents.error();
        return;
    }
    const io::XmlNode* cd = plist_dict(*contents);
    if (cd == nullptr) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto entries = string_dict_entries(*cd);
    if (!entries) {
        error_ = entries.error();
        return;
    }

    // .notdef 固定为 0 号；缺失时补一个空 .notdef 占位。
    std::vector<std::pair<std::string, std::string>> ordered;
    ordered.reserve(entries->size() + 1);
    bool has_notdef = false;
    for (auto& e : *entries) {
        if (e.first == ".notdef") {
            if (has_notdef) {
                error_ = ErrorCode::ParseError;
                return;
            }
            has_notdef = true;
            ordered.insert(ordered.begin(), std::move(e));
        } else {
            ordered.push_back(std::move(e));
        }
    }
    if (!has_notdef) ordered.insert(ordered.begin(), {".notdef", ""});
    if (ordered.size() > 65535u) {
        error_ = ErrorCode::OutOfRange;
        return;
    }

    std::unordered_map<std::string, std::uint16_t> name_to_gid;
    name_to_gid.reserve(ordered.size());
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        if (!name_to_gid.emplace(ordered[i].first, static_cast<std::uint16_t>(i)).second) {
            error_ = ErrorCode::ParseError;  // 字形名重复
            return;
        }
    }

    // 4) 解析全部 .glif
    const fs::path glyph_dir = directory / "glyphs";
    std::vector<RawGlyph> parsed(ordered.size());
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        const std::string& filename = ordered[i].second;
        if (filename.empty()) continue;  // 合成的空 .notdef
        // glif 文件名必须是 glyphs/ 下的纯文件名，拒绝目录穿越
        if (filename == "." || filename == ".." || filename.find('/') != std::string::npos ||
            filename.find('\\') != std::string::npos) {
            error_ = ErrorCode::ParseError;
            return;
        }
        auto doc = load_xml_file(glyph_dir / fs::path(filename));
        if (!doc) {
            error_ = doc.error();
            return;
        }
        const ErrorCode e = parse_glif(*doc, parsed[i]);
        if (e != ErrorCode::Ok) {
            error_ = e;
            return;
        }
    }

    // 5) 递归展开 component（在 y 向上坐标里做变换）
    std::vector<std::vector<std::vector<Point>>> resolved(ordered.size());
    std::vector<std::uint8_t> state(ordered.size(), 0);
    const Resolver resolver{&parsed, &name_to_gid, &resolved, &state};
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        const ErrorCode e = resolver.resolve(static_cast<std::uint16_t>(i), 0);
        if (e != ErrorCode::Ok) {
            error_ = e;
            return;
        }
    }

    // 6) 输出：y 翻转为向下（与 Type1/ttf 后端一致），建 cmap；同时保留 y 向上的曲线轮廓
    std::vector<GlyphCurve> curves(ordered.size());
    {
        std::vector<std::uint8_t> cstate(ordered.size(), 0);
        const CurveResolver cresolver{&parsed, &name_to_gid, &curves, &cstate};
        for (std::size_t i = 0; i < ordered.size(); ++i) {
            const ErrorCode e = cresolver.resolve(static_cast<std::uint16_t>(i), 0);
            if (e != ErrorCode::Ok) {
                error_ = e;
                return;
            }
        }
    }
    glyphs_.assign(ordered.size(), GlyphData{});
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        const double w = parsed[i].advance;
        if (w < 0.0) {
            error_ = ErrorCode::ParseError;
            return;
        }
        glyphs_[i].advance = static_cast<std::uint16_t>(
            std::min<double>(65535.0, std::round(w)));
        glyphs_[i].curve = std::move(curves[i]);
        for (const std::vector<Point>& contour : resolved[i]) {
            std::vector<Point> flipped;
            flipped.reserve(contour.size());
            for (const Point& p : contour) flipped.emplace_back(p.x, -p.y);
            glyphs_[i].contours.push_back(std::move(flipped));
        }
        if (i != 0) {
            for (const char32_t cp : parsed[i].unicodes) {
                cmap_.emplace(cp, static_cast<std::uint16_t>(i));  // 同码点先到先得
            }
        }
    }
}

std::uint16_t UfoBackend::glyph_index(char32_t codepoint) const noexcept {
    if (!valid_) return 0;
    const auto it = cmap_.find(codepoint);
    return it == cmap_.end() ? 0 : it->second;
}

std::uint16_t UfoBackend::advance_units(std::uint16_t glyph) const noexcept {
    if (!valid_ || glyph >= glyphs_.size()) return 0;
    return glyphs_[glyph].advance;
}

TtfMetrics UfoBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0)) return TtfMetrics{};
    const double s = pixel_size / upem_;
    return TtfMetrics{ascender_ * s, descender_ * s, 0.0};
}

Result<TtfGlyph> UfoBackend::glyph(char32_t codepoint, double pixel_size) const noexcept {
    return glyph_id(glyph_index(codepoint), pixel_size);
}

Result<TtfGlyph> UfoBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    if (!valid_) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (gid >= glyphs_.size()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    const double s = pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    const double advance_px = static_cast<double>(glyphs_[gid].advance) * s;
    return rasterize_contours(glyphs_[gid].contours, s > 0.0 ? s : 1.0, advance_px);
}

Result<GlyphCurve> UfoBackend::outline_curve(std::uint16_t gid) const noexcept {
    if (!valid_) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (gid >= glyphs_.size()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    return glyphs_[gid].curve;
}

Result<GlyphOutline> UfoBackend::glyph_outline(char32_t codepoint,
                                               double pixel_size) const noexcept {
    return glyph_outline_id(glyph_index(codepoint), pixel_size);
}

Result<GlyphOutline> UfoBackend::glyph_outline_id(std::uint16_t gid,
                                                  double pixel_size) const noexcept {
    if (!valid_) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (gid >= glyphs_.size()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    GlyphOutline out;
    const double s = pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    out.advance_x = static_cast<double>(glyphs_[gid].advance) * s;
    out.contours = glyphs_[gid].contours;
    for (std::vector<Point>& contour : out.contours) {
        for (Point& p : contour) {
            p.x *= s;
            p.y *= s;
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
