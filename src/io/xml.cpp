// io/xml.cpp —— 最小 XML 只读解析实现（递归下降，零第三方依赖）
#include "termchart/io/xml.hpp"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace termchart::io {
namespace {

void append_utf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80u) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

bool is_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool is_name_char(char c) noexcept {
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
        return true;
    }
    return c == '_' || c == '-' || c == '.' || c == ':';
}

class Parser {
public:
    explicit Parser(std::string_view text) noexcept : text_(text) {}

    Result<XmlNode> run() noexcept {
        std::size_t i = 0;
        if (text_.size() >= 3 && static_cast<unsigned char>(text_[0]) == 0xEF &&
            static_cast<unsigned char>(text_[1]) == 0xBB &&
            static_cast<unsigned char>(text_[2]) == 0xBF) {
            i = 3;
        }
        if (!skip_misc(i)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (i >= text_.size() || text_[i] != '<') {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        XmlNode root;
        if (!parse_element(i, root, 0)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (!skip_misc(i) || i != text_.size()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        return root;
    }

private:
    static constexpr int kMaxDepth = 64;

    // 跳过空白、注释、处理指令与 DOCTYPE；返回是否合法。
    bool skip_misc(std::size_t& i) const noexcept {
        for (;;) {
            while (i < text_.size() && is_space(text_[i])) {
                ++i;
            }
            if (i + 1 >= text_.size() || text_[i] != '<') {
                return true;
            }
            if (text_.compare(i, 4, "<!--") == 0) {
                const std::size_t end = text_.find("-->", i + 4);
                if (end == std::string_view::npos) {
                    return false;
                }
                i = end + 3;
                continue;
            }
            if (text_.compare(i, 2, "<?") == 0) {
                const std::size_t end = text_.find("?>", i + 2);
                if (end == std::string_view::npos) {
                    return false;
                }
                i = end + 2;
                continue;
            }
            if (text_.compare(i, 9, "<!DOCTYPE") == 0) {
                std::size_t j = i + 9;
                int bracket = 0;
                while (j < text_.size()) {
                    const char c = text_[j];
                    if (c == '[') {
                        ++bracket;
                    } else if (c == ']') {
                        if (bracket > 0) --bracket;
                    } else if (c == '>' && bracket == 0) {
                        break;
                    }
                    ++j;
                }
                if (j >= text_.size()) {
                    return false;
                }
                i = j + 1;
                continue;
            }
            return true;
        }
    }

    bool parse_name(std::size_t& i, std::string& out) const noexcept {
        const std::size_t begin = i;
        while (i < text_.size() && is_name_char(text_[i])) {
            ++i;
        }
        if (i == begin) {
            return false;
        }
        out.assign(text_.substr(begin, i - begin));
        return true;
    }

    bool parse_attrs(std::size_t& i, XmlNode& node) const noexcept {
        for (;;) {
            while (i < text_.size() && is_space(text_[i])) {
                ++i;
            }
            if (i >= text_.size()) {
                return false;
            }
            if (text_[i] == '>' || text_[i] == '/') {
                return true;
            }
            std::string key;
            if (!parse_name(i, key)) {
                return false;
            }
            while (i < text_.size() && is_space(text_[i])) {
                ++i;
            }
            if (i >= text_.size() || text_[i] != '=') {
                return false;
            }
            ++i;
            while (i < text_.size() && is_space(text_[i])) {
                ++i;
            }
            if (i >= text_.size() || (text_[i] != '"' && text_[i] != '\'')) {
                return false;
            }
            const char quote = text_[i];
            ++i;
            const std::size_t begin = i;
            const std::size_t end = text_.find(quote, begin);
            if (end == std::string_view::npos) {
                return false;
            }
            std::string value = xml_decode_entities(text_.substr(begin, end - begin));
            i = end + 1;
            node.attrs.emplace_back(std::move(key), std::move(value));
        }
    }

    bool parse_element(std::size_t& i, XmlNode& node, int depth) const noexcept {
        if (depth > kMaxDepth) {
            return false;
        }
        if (i >= text_.size() || text_[i] != '<' || text_.compare(i, 2, "</") == 0 ||
            text_.compare(i, 2, "<?") == 0 || text_.compare(i, 4, "<!--") == 0 ||
            text_.compare(i, 9, "<![CDATA[") == 0 || text_.compare(i, 2, "<!") == 0) {
            return false;
        }
        ++i;  // '<'
        if (!parse_name(i, node.name)) {
            return false;
        }
        if (!parse_attrs(i, node)) {
            return false;
        }
        if (i >= text_.size()) {
            return false;
        }
        if (text_[i] == '/') {
            ++i;
            if (i >= text_.size() || text_[i] != '>') {
                return false;
            }
            ++i;
            return true;
        }
        if (text_[i] != '>') {
            return false;
        }
        ++i;
        for (;;) {
            const std::size_t text_begin = i;
            while (i < text_.size() && text_[i] != '<') {
                ++i;
            }
            if (i > text_begin) {
                node.text += xml_decode_entities(text_.substr(text_begin, i - text_begin));
            }
            if (i >= text_.size()) {
                return false;
            }
            if (text_.compare(i, 4, "<!--") == 0) {
                const std::size_t end = text_.find("-->", i + 4);
                if (end == std::string_view::npos) {
                    return false;
                }
                i = end + 3;
                continue;
            }
            if (text_.compare(i, 9, "<![CDATA[") == 0) {
                const std::size_t end = text_.find("]]>", i + 9);
                if (end == std::string_view::npos) {
                    return false;
                }
                node.text.append(text_.substr(i + 9, end - i - 9));
                i = end + 3;
                continue;
            }
            if (text_.compare(i, 2, "</") == 0) {
                i += 2;
                std::string close;
                if (!parse_name(i, close) || close != node.name) {
                    return false;
                }
                while (i < text_.size() && is_space(text_[i])) {
                    ++i;
                }
                if (i >= text_.size() || text_[i] != '>') {
                    return false;
                }
                ++i;
                return true;
            }
            if (text_.compare(i, 2, "<?") == 0) {
                const std::size_t end = text_.find("?>", i + 2);
                if (end == std::string_view::npos) {
                    return false;
                }
                i = end + 2;
                continue;
            }
            XmlNode child_node;
            if (!parse_element(i, child_node, depth + 1)) {
                return false;
            }
            node.children.push_back(std::move(child_node));
        }
    }

    std::string_view text_;
};

}  // namespace

const std::string* XmlNode::attribute(std::string_view key) const noexcept {
    for (const auto& kv : attrs) {
        if (kv.first == key) {
            return &kv.second;
        }
    }
    return nullptr;
}

const XmlNode* XmlNode::child(std::string_view key) const noexcept {
    for (const XmlNode& c : children) {
        if (c.name == key) {
            return &c;
        }
    }
    return nullptr;
}

std::vector<const XmlNode*> XmlNode::children_named(std::string_view key) const {
    std::vector<const XmlNode*> out;
    for (const XmlNode& c : children) {
        if (c.name == key) {
            out.push_back(&c);
        }
    }
    return out;
}

std::string xml_decode_entities(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    std::size_t i = 0;
    while (i < raw.size()) {
        if (raw[i] != '&') {
            out.push_back(raw[i]);
            ++i;
            continue;
        }
        const std::size_t semi = raw.find(';', i + 1);
        if (semi == std::string_view::npos || semi - i < 2 || semi - i > 12) {
            out.push_back(raw[i]);
            ++i;
            continue;
        }
        const std::string_view body = raw.substr(i + 1, semi - i - 1);
        if (body == "amp") {
            out.push_back('&');
        } else if (body == "lt") {
            out.push_back('<');
        } else if (body == "gt") {
            out.push_back('>');
        } else if (body == "quot") {
            out.push_back('"');
        } else if (body == "apos") {
            out.push_back('\'');
        } else if (body.size() >= 2 && body[0] == '#') {
            std::uint32_t cp = 0;
            bool ok = true;
            if (body[1] == 'x' || body[1] == 'X') {
                if (body.size() < 3) {
                    ok = false;
                }
                for (std::size_t k = 2; ok && k < body.size(); ++k) {
                    const char c = body[k];
                    std::uint32_t d = 0;
                    if (c >= '0' && c <= '9') {
                        d = static_cast<std::uint32_t>(c - '0');
                    } else if (c >= 'a' && c <= 'f') {
                        d = static_cast<std::uint32_t>(c - 'a' + 10);
                    } else if (c >= 'A' && c <= 'F') {
                        d = static_cast<std::uint32_t>(c - 'A' + 10);
                    } else {
                        ok = false;
                        break;
                    }
                    cp = (cp << 4) | d;
                    if (cp > 0x10FFFFu) {
                        ok = false;
                    }
                }
            } else {
                for (std::size_t k = 1; ok && k < body.size(); ++k) {
                    const char c = body[k];
                    if (c < '0' || c > '9') {
                        ok = false;
                        break;
                    }
                    cp = cp * 10 + static_cast<std::uint32_t>(c - '0');
                    if (cp > 0x10FFFFu) {
                        ok = false;
                    }
                }
            }
            if (ok && cp != 0 && cp <= 0x10FFFFu) {
                append_utf8(out, cp);
            } else {
                out.push_back('&');
                out.append(body);
                out.push_back(';');
            }
        } else {
            // 未知实体：原样保留，不猜测。
            out.append(raw.substr(i, semi - i + 1));
        }
        i = semi + 1;
    }
    return out;
}

Result<XmlNode> parse_xml(std::string_view doc) noexcept {
    Parser p(doc);
    return p.run();
}

}  // namespace termchart::io
