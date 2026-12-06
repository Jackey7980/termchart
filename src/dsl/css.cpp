#include "termchart/dsl/css.hpp"

#include <algorithm>
#include <cstddef>

namespace termchart::dsl {
namespace {

std::string trim(std::string_view s) {
    const std::size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string_view::npos) {
        return {};
    }
    const std::size_t e = s.find_last_not_of(" \t\r\n");
    return std::string(s.substr(b, e - b + 1));
}

std::string strip_comments(std::string_view source) {
    std::string out;
    out.reserve(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        if (i + 1 < source.size() && source[i] == '/' && source[i + 1] == '*') {
            const std::size_t end = source.find("*/", i + 2);
            i = end == std::string_view::npos ? source.size() - 1 : end + 1;
            continue;
        }
        out.push_back(source[i]);
    }
    return out;
}

void parse_simple(std::string_view token, CssSelector& selector) {
    std::size_t start = 0;
    std::size_t i = 0;
    for (; i <= token.size(); ++i) {
        if (i == token.size() || token[i] == '#' || token[i] == '.' || token[i] == ':') {
            if (i > start) {
                const std::string head(token.substr(start, i - start));
                if (selector.type.empty() && start == 0) {
                    selector.type = head;
                }
            }
            if (i == token.size()) {
                break;
            }
            const char mark = token[i];
            const std::size_t next = i + 1;
            std::size_t end = next;
            while (end < token.size() && token[end] != '#' && token[end] != '.' &&
                   token[end] != ':') {
                ++end;
            }
            const std::string value(token.substr(next, end - next));
            if (mark == '#') {
                selector.id = value;
            } else if (mark == '.') {
                selector.class_name = value;
            } else {
                selector.pseudo = value;
            }
            start = end;
            i = end;
            if (i == token.size()) {
                break;
            }
            --i;
        }
    }
}

CssSelector parse_selector(std::string_view text) {
    CssSelector selector;
    std::vector<std::string> tokens;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == ' ' || text[i] == '\t' || text[i] == '\n') {
            if (i > start) {
                tokens.push_back(trim(text.substr(start, i - start)));
            }
            start = i + 1;
        }
    }
    if (tokens.empty()) {
        return selector;
    }
    for (std::size_t i = 0; i + 1 < tokens.size(); ++i) {
        CssSelector ancestor;
        parse_simple(tokens[i], ancestor);
        selector.ancestors.push_back(ancestor.type.empty() ? tokens[i] : ancestor.type);
    }
    parse_simple(tokens.back(), selector);
    return selector;
}

}  // namespace

std::size_t CssSelector::specificity() const noexcept {
    return (id.empty() ? 0u : 100u) + (class_name.empty() ? 0u : 10u) +
           (pseudo.empty() ? 0u : 10u) + ancestors.size() + (type.empty() ? 0u : 1u);
}

std::string resolve_css_var(std::string_view value, const CssSheet& sheet) {
    if (value.size() > 1 && value.front() == '$') {
        const auto it = sheet.variables.find(std::string(value.substr(1)));
        if (it != sheet.variables.end()) {
            return it->second;
        }
    }
    return std::string(value);
}

CssSheet parse_css(std::string_view source) {
    const std::string text = strip_comments(source);
    CssSheet sheet;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t open = text.find('{', pos);
        if (open == std::string::npos) {
            break;
        }
        const std::size_t close = text.find('}', open + 1);
        if (close == std::string::npos) {
            break;
        }
        CssRule rule;
        rule.selector = parse_selector(std::string_view(text).substr(pos, open - pos));
        const std::string_view body(text.data() + open + 1, close - open - 1);
        std::size_t decl_start = 0;
        while (decl_start <= body.size()) {
            const std::size_t end = body.find(';', decl_start);
            const std::string piece =
                trim(body.substr(decl_start, end == std::string_view::npos
                                                  ? std::string_view::npos
                                                  : end - decl_start));
            const std::size_t colon = piece.find(':');
            if (colon != std::string::npos) {
                const std::string property = trim(std::string_view(piece).substr(0, colon));
                const std::string value = trim(std::string_view(piece).substr(colon + 1));
                if (property.starts_with("--")) {
                    sheet.variables[property.substr(2)] = value;
                } else if (!property.empty()) {
                    rule.declarations.push_back(CssDeclaration{property, value});
                }
            }
            if (end == std::string_view::npos) {
                break;
            }
            decl_start = end + 1;
        }
        if (!rule.declarations.empty()) {
            rule.order = sheet.rules.size();
            sheet.rules.push_back(std::move(rule));
        }
        pos = close + 1;
    }
    return sheet;
}

}  // namespace termchart::dsl
