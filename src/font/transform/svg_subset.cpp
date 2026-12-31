// svg_subset.cpp —— SVG 彩色表子集化（规范布局 + gzip + glyph<id> 重映射 + 闭包）
#include "src/font/transform/svg_subset.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/svg_glyph.hpp"
#include "termchart/io/xml.hpp"

namespace termchart::font::transform {
namespace {

namespace pd = termchart::font::parse::detail;
namespace io = termchart::io;

std::string escape_xml(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (const char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

void serialize(const io::XmlNode& n, std::string& out) {
    out += '<';
    out += n.name;
    for (const auto& [k, v] : n.attrs) {
        out += ' ';
        out += k;
        out += "=\"";
        out += escape_xml(v);
        out += '"';
    }
    if (n.children.empty() && n.text.empty()) {
        out += "/>";
        return;
    }
    out += '>';
    if (!n.text.empty()) out += escape_xml(n.text);
    for (const io::XmlNode& c : n.children) serialize(c, out);
    out += "</";
    out += n.name;
    out += '>';
}

std::string trim_ref(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    const auto ws = [](unsigned char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '"' || c == '\'';
    };
    while (a < b && ws(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && ws(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool parse_glyph_id(const std::string& id, std::uint32_t& out) {
    if (id.size() <= 5 || id.size() > 15 || id.compare(0, 5, "glyph") != 0) return false;
    std::uint64_t v = 0;
    for (std::size_t i = 5; i < id.size(); ++i) {
        if (id[i] < '0' || id[i] > '9') return false;
        v = v * 10 + static_cast<std::uint64_t>(id[i] - '0');
        if (v > 0xFFFFFFFFull) return false;
    }
    out = static_cast<std::uint32_t>(v);
    return true;
}

void collect_ids(const io::XmlNode& node, std::vector<const io::XmlNode*>& nodes,
                 std::unordered_map<std::string, const io::XmlNode*>& by_id) {
    if (const std::string* idp = node.attribute("id")) {
        if (!idp->empty() && by_id.count(*idp) == 0) {
            by_id.emplace(*idp, &node);
            nodes.push_back(&node);
        }
    }
    for (const io::XmlNode& c : node.children) collect_ids(c, nodes, by_id);
}

void collect_refs(const std::string& value, std::vector<std::string>& refs) {
    std::size_t pos = 0;
    while ((pos = value.find("url(", pos)) != std::string::npos) {
        const std::size_t close = value.find(')', pos + 4);
        if (close == std::string::npos) break;
        const std::size_t hash = value.find('#', pos + 4);
        if (hash == std::string::npos || hash > close) {
            pos = close + 1;
            continue;
        }
        const std::string id = trim_ref(value.substr(hash + 1, close - hash - 1));
        if (!id.empty()) refs.push_back(id);
        pos = close + 1;
    }
    if (!value.empty() && value[0] == '#') {
        const std::string id = trim_ref(value.substr(1));
        if (!id.empty()) refs.push_back(id);
    }
}

struct Ctx {
    const std::vector<std::int32_t>* old_to_new = nullptr;
    std::unordered_map<std::string, std::string> rename;  // 旧 id → 新 id
    std::unordered_set<std::string> glyph_ids;            // 文档内字形元素 id
    std::unordered_set<std::string> required;             // 需保留的非字形 id 闭包
    std::unordered_set<std::uint32_t> dropped;            // 被裁掉的旧字形 gid
    std::uint16_t min_new = 0;
    std::uint16_t max_new = 0;
    bool has_kept = false;
};

std::string rewrite_value(const std::string& v, const Ctx& ctx) {
    if (v.size() > 1 && v[0] == '#') {
        const std::string id = trim_ref(v.substr(1));
        const auto it = ctx.rename.find(id);
        if (it != ctx.rename.end()) return "#" + it->second;
        if (ctx.glyph_ids.count(id) != 0) return {};  // 指向被裁字形，清空引用
        return v;
    }
    if (v.find("url(") == std::string::npos) return v;
    std::string out = v;
    std::size_t pos = 0;
    while ((pos = out.find("url(", pos)) != std::string::npos) {
        const std::size_t close = out.find(')', pos + 4);
        if (close == std::string::npos) break;
        const std::size_t hash = out.find('#', pos + 4);
        if (hash == std::string::npos || hash > close) {
            pos = close + 1;
            continue;
        }
        const std::string id = trim_ref(out.substr(hash + 1, close - hash - 1));
        std::string repl;
        const auto it = ctx.rename.find(id);
        if (it != ctx.rename.end()) {
            repl = "url(#" + it->second + ")";
        } else if (ctx.glyph_ids.count(id) != 0) {
            repl = "none";
        } else {
            pos = close + 1;
            continue;
        }
        out.replace(pos, close + 1 - pos, repl);
        pos += repl.size();
    }
    return out;
}

bool is_container(const std::string& name) {
    return name == "svg" || name == "g" || name == "defs" || name == "style" ||
           name == "title" || name == "desc" || name == "metadata" || name == "linearGradient" ||
           name == "radialGradient" || name == "clipPath" || name == "mask" ||
           name == "pattern" || name == "symbol" || name == "filter" || name == "marker" ||
           name == "switch";
}

bool filter_node(const io::XmlNode& in, Ctx& ctx, bool inside_glyph, bool is_root,
                 io::XmlNode& out) {
    if (in.name == "script" || in.name == "foreignObject") return false;
    const std::string* idp = in.attribute("id");
    const std::string id = idp != nullptr ? *idp : "";
    const bool is_glyph = !id.empty() && ctx.glyph_ids.count(id) != 0;
    bool keep = false;
    if (is_glyph) {
        std::uint32_t old_gid = 0;
        if (!parse_glyph_id(id, old_gid) || ctx.rename.count(id) == 0) return false;
        const std::int32_t ng = (*ctx.old_to_new)[old_gid];
        if (ng < 0) return false;
        keep = true;
        if (!ctx.has_kept) {
            ctx.min_new = ctx.max_new = static_cast<std::uint16_t>(ng);
            ctx.has_kept = true;
        } else {
            ctx.min_new = std::min(ctx.min_new, static_cast<std::uint16_t>(ng));
            ctx.max_new = std::max(ctx.max_new, static_cast<std::uint16_t>(ng));
        }
    } else if (inside_glyph || is_root) {
        keep = true;
    } else if (!id.empty()) {
        keep = ctx.required.count(id) != 0;
    } else {
        keep = is_container(in.name);
    }
    if (!keep) return false;

    out.name = in.name;
    out.text = in.text;
    for (const auto& [k, v] : in.attrs) {
        std::string nv = rewrite_value(v, ctx);
        if (k == "id" && !id.empty()) {
            const auto it = ctx.rename.find(id);
            if (it != ctx.rename.end()) nv = it->second;
        }
        if (nv.empty() && (k == "href" || k == "xlink:href")) continue;
        out.attrs.emplace_back(k, std::move(nv));
    }
    const bool child_inside = inside_glyph || is_glyph;
    for (const io::XmlNode& c : in.children) {
        io::XmlNode kept;
        if (filter_node(c, ctx, child_inside, false, kept)) out.children.push_back(std::move(kept));
    }
    if (!is_root && !is_glyph && !child_inside && out.children.empty() && out.text.empty() &&
        (in.name == "g" || in.name == "defs" || in.name == "svg") &&
        (id.empty() || ctx.required.count(id) == 0)) {
        return false;
    }
    return true;
}

// 返回 1=保留，0=该区间无保留字形，-1=解析失败。
int subset_doc(const SvgSubsetRange& range, const std::vector<std::int32_t>& old_to_new,
               pd::SvgDocRecord& rec) {
    std::vector<std::uint16_t> kept_old;
    for (std::uint32_t g = range.first; g <= range.last; ++g) {
        if (g < old_to_new.size() && old_to_new[g] >= 0) {
            kept_old.push_back(static_cast<std::uint16_t>(g));
        }
    }
    if (kept_old.empty()) return 0;

    const std::string doc_text(reinterpret_cast<const char*>(range.doc.data()),
                               range.doc.size());
    auto root_res = io::parse_xml(doc_text);
    if (!root_res) return -1;

    std::vector<const io::XmlNode*> nodes;
    std::unordered_map<std::string, const io::XmlNode*> by_id;
    collect_ids(*root_res, nodes, by_id);

    Ctx ctx;
    ctx.old_to_new = &old_to_new;
    for (const io::XmlNode* n : nodes) {
        const std::string* idp = n->attribute("id");
        if (idp == nullptr) continue;
        std::uint32_t gid = 0;
        if (!parse_glyph_id(*idp, gid) || gid >= old_to_new.size()) continue;
        if (gid < range.first || gid > range.last) continue;
        ctx.glyph_ids.insert(*idp);
    }

    rec.doc.clear();
    if (ctx.glyph_ids.empty()) {
        // 无 glyph<id> 元素的旧式文档：原样保留，区间取保留 gid 的最小/最大新号。
        std::uint16_t mn = 0xFFFFu;
        std::uint16_t mx = 0;
        for (const std::uint16_t g : kept_old) {
            const auto ng = static_cast<std::uint16_t>(old_to_new[g]);
            mn = std::min(mn, ng);
            mx = std::max(mx, ng);
        }
        rec.first = mn;
        rec.last = mx;
        rec.doc = range.doc;
        return 1;
    }

    std::unordered_set<std::string> targets;
    for (const std::string& id : ctx.glyph_ids) {
        std::uint32_t gid = 0;
        if (!parse_glyph_id(id, gid)) continue;
        const std::int32_t ng = old_to_new[gid];
        if (ng >= 0) {
            ctx.rename[id] = "glyph" + std::to_string(ng);
            targets.insert(ctx.rename[id]);
        }
    }
    // 非字形 id 与目标字形 id 冲突时改名。
    std::unordered_set<std::string> used = targets;
    for (const auto& [id, node] : by_id) used.insert(id);
    for (const auto& [id, node] : by_id) {
        if (ctx.glyph_ids.count(id) != 0) continue;
        if (targets.count(id) == 0) continue;
        std::string cand = "tc_" + id;
        int suffix = 2;
        while (used.count(cand) != 0) cand = "tc_" + id + "_" + std::to_string(suffix++);
        used.insert(cand);
        ctx.rename.emplace(id, std::move(cand));
    }

    // 引用闭包：从保留字形元素出发，跟踪 url(#..)/href="#.." 直到不动点。
    std::vector<const io::XmlNode*> work;
    for (const io::XmlNode* n : nodes) {
        const std::string* idp = n->attribute("id");
        if (idp == nullptr) continue;
        if (ctx.glyph_ids.count(*idp) != 0 && ctx.rename.count(*idp) != 0) {
            work.push_back(n);
        }
    }
    while (!work.empty()) {
        const io::XmlNode* n = work.back();
        work.pop_back();
        std::vector<std::string> refs;
        for (const auto& [k, v] : n->attrs) {
            (void)k;
            collect_refs(v, refs);
        }
        for (const std::string& ref : refs) {
            if (ctx.glyph_ids.count(ref) != 0) continue;
            const auto it = by_id.find(ref);
            if (it == by_id.end()) continue;
            if (ctx.required.insert(ref).second) work.push_back(it->second);
        }
    }

    io::XmlNode out_root;
    if (!filter_node(*root_res, ctx, false, true, out_root) || !ctx.has_kept) return 0;

    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
    serialize(out_root, xml);
    rec.first = ctx.min_new;
    rec.last = ctx.max_new;
    rec.doc.assign(xml.begin(), xml.end());
    return 1;
}

}  // namespace

Result<std::vector<SvgSubsetRange>> parse_svg_ranges_for_subset(
    const std::vector<std::uint8_t>& table, std::uint16_t old_n) noexcept {
    try {
        if (table.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        pd::SfntTable span{};
        span.data = table.data();
        span.length = static_cast<std::uint32_t>(table.size());
        auto parsed = pd::parse_svg_table(span);
        if (!parsed) return Unexpected<ErrorCode>(parsed.error());
        std::vector<SvgSubsetRange> out;
        out.reserve(parsed->ranges.size());
        for (const auto& r : parsed->ranges) {
            if (r.last >= old_n) return Unexpected<ErrorCode>(ErrorCode::ParseError);
            auto doc = pd::decode_svg_document(parsed->bytes.data() + r.offset, r.length);
            if (!doc) return Unexpected<ErrorCode>(doc.error());
            SvgSubsetRange sr;
            sr.first = r.first;
            sr.last = r.last;
            sr.doc.assign(doc->begin(), doc->end());
            out.push_back(std::move(sr));
        }
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> rebuild_svg_table_subset(
    const std::vector<SvgSubsetRange>& ranges, std::uint16_t old_n,
    const std::vector<std::int32_t>& old_to_new) noexcept {
    try {
        if (old_to_new.size() != static_cast<std::size_t>(old_n)) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        std::vector<pd::SvgDocRecord> recs;
        for (const SvgSubsetRange& r : ranges) {
            pd::SvgDocRecord rec;
            const int rc = subset_doc(r, old_to_new, rec);
            if (rc < 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
            if (rc > 0) recs.push_back(std::move(rec));
        }
        if (recs.empty()) return std::vector<std::uint8_t>{};
        std::sort(recs.begin(), recs.end(),
                  [](const pd::SvgDocRecord& a, const pd::SvgDocRecord& b) {
                      return a.first < b.first;
                  });
        std::vector<std::uint8_t> bytes = pd::build_svg_table(recs);
        if (bytes.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        return bytes;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

}  // namespace termchart::font::transform
