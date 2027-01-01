// ufo_writer.cpp —— L06 字体写侧：UFO 目录写回（P5）
#include "termchart/font/transform/ufo_writer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace termchart::font::transform {
namespace {

namespace parse = termchart::font::parse;

constexpr std::uint32_t kMaxGlyphCount = 65535u;

bool is_finite(double v) noexcept {
    return std::isfinite(v);
}

std::string xml_escape(std::string_view text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (const char c : text) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            case '\'':
                out += "&apos;";
                break;
            default:
                out.push_back(c);
                break;
        }
    }
    return out;
}

// 数值格式化：整数原样输出，其余保留最多 6 位小数并去掉尾随 0（确定性输出）。
std::string format_number(double v) {
    const double rounded = std::round(v);
    if (std::fabs(v - rounded) <= 1e-9 * std::max(1.0, std::fabs(v)) &&
        std::fabs(rounded) < 1e15) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(rounded));
        return buf;
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6f", v);
    std::string s = buf;
    const std::size_t dot = s.find('.');
    if (dot != std::string::npos) {
        std::size_t end = s.size();
        while (end > dot + 1 && s[end - 1] == '0') --end;
        if (end == dot + 1) --end;
        s.resize(end);
    }
    if (s == "-0") s = "0";
    return s;
}

std::string format_unicode_hex(char32_t cp) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04X", static_cast<unsigned int>(cp));
    return buf;
}

// 字形名 → 安全文件名主干：只保留 [A-Za-z0-9._-]，其余替换为 '_'。
std::string sanitize_file_stem(std::string_view name) {
    std::string out;
    out.reserve(name.size());
    for (const char c : name) {
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                        c == '.' || c == '_' || c == '-';
        out.push_back(ok ? c : '_');
    }
    if (out.empty() || out == "." || out == "..") return "glyph";
    return out;
}

std::string lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

bool valid_unicode_scalar(char32_t cp) noexcept {
    if (cp > 0x10FFFFu) return false;
    if (cp >= 0xD800u && cp <= 0xDFFFu) return false;
    return true;
}

bool outline_valid(const parse::GlyphCurve& outline) noexcept {
    for (const parse::CurveContour& contour : outline.contours) {
        for (const parse::CurveSegment& seg : contour.segments) {
            if (!is_finite(seg.x1) || !is_finite(seg.y1) || !is_finite(seg.x2) ||
                !is_finite(seg.y2) || !is_finite(seg.x) || !is_finite(seg.y)) {
                return false;
            }
        }
    }
    return true;
}

std::string make_boundary_plist(std::string_view body) {
    std::string out;
    out.reserve(body.size() + 256);
    out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out += "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
           "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n";
    out += "<plist version=\"1.0\">\n";
    out += body;
    out += "</plist>\n";
    return out;
}

struct PointOut {
    double x = 0.0;
    double y = 0.0;
    const char* type = nullptr;  // nullptr → offcurve（不写 type 属性）
};

void append_glif(std::string& out, const UfoGlyphData& glyph, const std::string& name,
                 std::uint32_t format_version) {
    const bool v2 = format_version != 1;
    out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out += "<glyph name=\"";
    out += xml_escape(name);
    out += "\" format=\"";
    out += (v2 ? "2" : "1");
    out += "\">\n";
    out += "  <advance width=\"";
    out += format_number(glyph.advance);
    out += "\"/>\n";
    for (const char32_t cp : glyph.unicodes) {
        out += "  <unicode hex=\"";
        out += format_unicode_hex(cp);
        out += "\"/>\n";
    }
    if (v2) out += "  <outline>\n";
    const char* contour_indent = v2 ? "    " : "  ";
    const char* point_indent = v2 ? "      " : "    ";

    for (const parse::CurveContour& contour : glyph.outline.contours) {
        if (contour.segments.empty()) continue;
        std::vector<PointOut> pts;
        bool started = false;
        bool closed = false;
        for (const parse::CurveSegment& seg : contour.segments) {
            if (closed) break;
            switch (seg.kind) {
                case parse::CurveSegmentKind::Move:
                    if (!started) {
                        pts.push_back(PointOut{seg.x, seg.y, "move"});
                        started = true;
                    }
                    break;
                case parse::CurveSegmentKind::Line:
                    if (started) pts.push_back(PointOut{seg.x, seg.y, "line"});
                    break;
                case parse::CurveSegmentKind::Quadratic:
                    if (started) {
                        pts.push_back(PointOut{seg.x1, seg.y1, nullptr});
                        pts.push_back(PointOut{seg.x, seg.y, "qcurve"});
                    }
                    break;
                case parse::CurveSegmentKind::Cubic:
                    if (started) {
                        pts.push_back(PointOut{seg.x1, seg.y1, nullptr});
                        pts.push_back(PointOut{seg.x2, seg.y2, nullptr});
                        pts.push_back(PointOut{seg.x, seg.y, "curve"});
                    }
                    break;
                case parse::CurveSegmentKind::Close:
                    closed = true;
                    break;
            }
        }
        if (pts.empty()) continue;
        out += contour_indent;
        out += "<contour>\n";
        for (const PointOut& p : pts) {
            out += point_indent;
            out += "<point x=\"";
            out += format_number(p.x);
            out += "\" y=\"";
            out += format_number(p.y);
            out += "\"";
            if (p.type != nullptr) {
                out += " type=\"";
                out += p.type;
                out += "\"";
            }
            out += "/>\n";
        }
        out += contour_indent;
        out += "</contour>\n";
    }
    if (v2) out += "  </outline>\n";
    out += "</glyph>\n";
}

Status write_text_file(const std::filesystem::path& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return ErrorCode::IoError;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!out) return ErrorCode::IoError;
    out.close();
    if (!out) return ErrorCode::IoError;
    return ErrorCode::Ok;
}

Status ensure_directory(const std::filesystem::path& dir) {
    std::error_code ec;
    if (std::filesystem::exists(dir, ec)) {
        if (ec) return ErrorCode::IoError;
        if (!std::filesystem::is_directory(dir, ec) || ec) return ErrorCode::IoError;
        return ErrorCode::Ok;
    }
    std::filesystem::create_directories(dir, ec);
    if (ec) return ErrorCode::IoError;
    if (!std::filesystem::is_directory(dir, ec) || ec) return ErrorCode::IoError;
    return ErrorCode::Ok;
}

}  // namespace

Status write_ufo(const std::filesystem::path& directory, const UfoFontInfo& font_info,
                 const std::vector<UfoGlyphData>& glyphs) noexcept {
    try {
        // --- 参数校验 ---
        if (font_info.format_version < 1 || font_info.format_version > 3) {
            return ErrorCode::InvalidArgument;
        }
        if (!is_finite(font_info.units_per_em) || font_info.units_per_em <= 0.0 ||
            !is_finite(font_info.ascender) || !is_finite(font_info.descender)) {
            return ErrorCode::InvalidArgument;
        }
        if (glyphs.size() > kMaxGlyphCount) return ErrorCode::OutOfRange;

        // 显式字形名不得重复。
        std::unordered_set<std::string> explicit_names;
        for (const UfoGlyphData& g : glyphs) {
            if (!g.name.empty() && !explicit_names.insert(g.name).second) {
                return ErrorCode::InvalidArgument;
            }
        }
        for (const UfoGlyphData& g : glyphs) {
            if (!is_finite(g.advance) || g.advance < 0.0) return ErrorCode::InvalidArgument;
            for (const char32_t cp : g.unicodes) {
                if (!valid_unicode_scalar(cp)) return ErrorCode::InvalidArgument;
            }
            if (!outline_valid(g.outline)) return ErrorCode::InvalidArgument;
        }

        // --- 目录准备 ---
        const std::filesystem::path glyphs_dir = directory / "glyphs";
        Status st = ensure_directory(directory);
        if (st != ErrorCode::Ok) return st;
        st = ensure_directory(glyphs_dir);
        if (st != ErrorCode::Ok) return st;

        // --- 解析字形名与文件名（保证唯一） ---
        std::vector<std::string> names;
        std::vector<std::string> file_stems;
        names.reserve(glyphs.size());
        file_stems.reserve(glyphs.size());
        std::unordered_set<std::string> used_names;
        std::unordered_set<std::string> used_files;
        for (std::size_t i = 0; i < glyphs.size(); ++i) {
            std::string name = glyphs[i].name;
            const bool auto_name = name.empty();
            if (auto_name) {
                char buf[32];
                if (i == 0) {
                    name = ".notdef";
                } else {
                    std::snprintf(buf, sizeof(buf), "glyph%05u", static_cast<unsigned>(i));
                    name = buf;
                }
            }
            if (auto_name) {
                std::string base = name;
                int suffix = 1;
                while (!used_names.insert(name).second) {
                    name = base + "_" + std::to_string(suffix++);
                }
            } else {
                used_names.insert(name);
            }
            std::string stem = sanitize_file_stem(name);
            if (used_files.count(lower_ascii(stem)) != 0) {
                const std::string base = stem;
                int suffix = 2;
                do {
                    stem = base + "_" + std::to_string(suffix++);
                } while (used_files.count(lower_ascii(stem)) != 0);
            }
            used_files.insert(lower_ascii(stem));
            names.push_back(std::move(name));
            file_stems.push_back(std::move(stem));
        }

        // --- metainfo.plist ---
        {
            std::string body;
            body += "  <dict>\n";
            body += "    <key>creator</key>\n";
            body += "    <string>termchart</string>\n";
            body += "    <key>formatVersion</key>\n";
            body += "    <integer>" + std::to_string(font_info.format_version) + "</integer>\n";
            body += "  </dict>\n";
            st = write_text_file(directory / "metainfo.plist", make_boundary_plist(body));
            if (st != ErrorCode::Ok) return st;
        }

        // --- fontinfo.plist ---
        {
            std::string body;
            body += "  <dict>\n";
            body += "    <key>familyName</key>\n";
            body += "    <string>" + xml_escape(font_info.family_name) + "</string>\n";
            body += "    <key>unitsPerEm</key>\n";
            body += "    <real>" + format_number(font_info.units_per_em) + "</real>\n";
            body += "    <key>ascender</key>\n";
            body += "    <real>" + format_number(font_info.ascender) + "</real>\n";
            body += "    <key>descender</key>\n";
            body += "    <real>" + format_number(font_info.descender) + "</real>\n";
            body += "  </dict>\n";
            st = write_text_file(directory / "fontinfo.plist", make_boundary_plist(body));
            if (st != ErrorCode::Ok) return st;
        }

        // --- glyphs/contents.plist ---
        {
            std::string body;
            body += "  <dict>\n";
            for (std::size_t i = 0; i < glyphs.size(); ++i) {
                body += "    <key>" + xml_escape(names[i]) + "</key>\n";
                body += "    <string>" + xml_escape(file_stems[i] + ".glif") + "</string>\n";
            }
            body += "  </dict>\n";
            st = write_text_file(glyphs_dir / "contents.plist", make_boundary_plist(body));
            if (st != ErrorCode::Ok) return st;
        }

        // --- glyphs/*.glif ---
        for (std::size_t i = 0; i < glyphs.size(); ++i) {
            std::string glif;
            glif.reserve(512);
            append_glif(glif, glyphs[i], names[i], font_info.format_version);
            st = write_text_file(glyphs_dir / (file_stems[i] + ".glif"), glif);
            if (st != ErrorCode::Ok) return st;
        }
        return ErrorCode::Ok;
    } catch (...) {
        return ErrorCode::IoError;
    }
}

}  // namespace termchart::font::transform
