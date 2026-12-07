#include "termchart/ingest/parsers/json_lexer.hpp"

#include <cstddef>
#include <string>

#include "termchart/io/char_predicate.hpp"
#include "termchart/util/utf8.hpp"

namespace termchart::ingest {

// 字符分类原语留在 L01_io（纯 constexpr 工具），这里只借用符号，不引入解析语义。
using io::hex_value;
using io::is_digit;
using io::is_hex_digit;
using io::is_space;

namespace {

bool is_number_start(char c) { return c == '-' || is_digit(c); }

}  // namespace

JsonLexer::JsonLexer(std::string_view source, JsonLexerOptions options) noexcept
    : src_(source), options_(options) {}

void JsonLexer::skip_space() noexcept {
    while (pos_ < src_.size() && is_space(src_[pos_])) {
        if (src_[pos_] == '\n') {
            ++line_;
            column_ = 1;
        } else {
            ++column_;
        }
        ++pos_;
    }
}

Result<JsonToken> JsonLexer::next() {
    skip_space();
    if (pos_ >= src_.size()) return JsonToken{};  // End

    const std::size_t start = pos_;
    const std::size_t start_line = line_;
    const std::size_t start_column = column_;
    const char c = src_[pos_];

    const auto make = [&](JsonTokenType type, std::size_t end) {
        JsonToken token;
        token.type = type;
        token.text = src_.substr(start, end - start);
        token.offset = start;
        token.line = start_line;
        token.column = start_column;
        return token;
    };
    const auto fail = [&]() {
        error_ = Diagnostic{start, start_line, start_column};
        return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
    };
    // 逐字节推进，保持行列与 pos_ 同步（token 的 line/column 已提前快照）。
    const auto advance = [&](std::size_t count) {
        for (std::size_t k = 0; k < count && pos_ < src_.size(); ++k) {
            if (src_[pos_] == '\n') {
                ++line_;
                column_ = 1;
            } else {
                ++column_;
            }
            ++pos_;
        }
    };

    switch (c) {
        case '{':
            if (depth_ + 1 > options_.max_depth) {
                error_ = Diagnostic{start, start_line, start_column};
                return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::OutOfRange));
            }
            ++depth_;
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::LBrace, pos_));
        case '}':
            if (depth_ == 0) return fail();
            --depth_;
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::RBrace, pos_));
        case '[':
            if (depth_ + 1 > options_.max_depth) {
                error_ = Diagnostic{start, start_line, start_column};
                return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::OutOfRange));
            }
            ++depth_;
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::LBracket, pos_));
        case ']':
            if (depth_ == 0) return fail();
            --depth_;
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::RBracket, pos_));
        case ':':
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::Colon, pos_));
        case ',':
            advance(1);
            return Result<JsonToken>(make(JsonTokenType::Comma, pos_));
        case '"':
            return lex_string();
        case 't':
            return lex_literal();
        case 'f':
            return lex_literal();
        case 'n':
            return lex_literal();
        default:
            if (is_number_start(c)) return lex_number();
            return fail();
    }
}

Result<JsonToken> JsonLexer::lex_string() {
    const std::size_t start = pos_;
    const std::size_t start_line = line_;
    const std::size_t start_column = column_;

    ++pos_;  // 跳过起始引号
    ++column_;
    while (pos_ < src_.size()) {
        const char c = src_[pos_];
        if (c == '\\') {
            // 转义：跳过反斜杠与其后一个字节；\uXXXX 的合法性交给 unescape_json_string，
            // 词法层只保证不会在转义中途误判收尾引号。
            if (pos_ + 1 >= src_.size()) break;
            pos_ += 2;
            column_ += 2;
            continue;
        }
        if (c == '"') {
            ++pos_;
            ++column_;
            JsonToken token;
            token.type = JsonTokenType::String;
            token.text = src_.substr(start, pos_ - start);
            token.offset = start;
            token.line = start_line;
            token.column = start_column;
            return Result<JsonToken>(token);
        }
        if (c == '\n') {
            // JSON 字符串里不允许裸换行；报错比默默接受更利于定位脏数据。
            break;
        }
        ++pos_;
        ++column_;
    }
    error_ = Diagnostic{start, start_line, start_column};
    return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
}

Result<JsonToken> JsonLexer::lex_number() {
    const std::size_t start = pos_;
    const std::size_t start_line = line_;
    const std::size_t start_column = column_;

    if (src_[pos_] == '-') {
        ++pos_;
        ++column_;
    }
    const std::size_t int_begin = pos_;
    while (pos_ < src_.size() && is_digit(src_[pos_])) {
        ++pos_;
        ++column_;
    }
    if (pos_ == int_begin) {
        error_ = Diagnostic{start, start_line, start_column};
        return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
    }
    // 前导零：JSON 不允许 01、-01 这类写法。
    if (src_[int_begin] == '0' && pos_ - int_begin > 1) {
        error_ = Diagnostic{start, start_line, start_column};
        return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
    }
    if (pos_ < src_.size() && src_[pos_] == '.') {
        ++pos_;
        ++column_;
        const std::size_t frac_begin = pos_;
        while (pos_ < src_.size() && is_digit(src_[pos_])) {
            ++pos_;
            ++column_;
        }
        if (pos_ == frac_begin) {
            error_ = Diagnostic{start, start_line, start_column};
            return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
        }
    }
    if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
        ++pos_;
        ++column_;
        if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) {
            ++pos_;
            ++column_;
        }
        const std::size_t exp_begin = pos_;
        while (pos_ < src_.size() && is_digit(src_[pos_])) {
            ++pos_;
            ++column_;
        }
        if (pos_ == exp_begin) {
            error_ = Diagnostic{start, start_line, start_column};
            return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
        }
    }

    JsonToken token;
    token.type = JsonTokenType::Number;
    token.text = src_.substr(start, pos_ - start);
    token.offset = start;
    token.line = start_line;
    token.column = start_column;
    return Result<JsonToken>(token);
}

Result<JsonToken> JsonLexer::lex_literal() {
    const std::size_t start = pos_;
    const std::size_t start_line = line_;
    const std::size_t start_column = column_;

    struct Literal {
        std::string_view text;
        JsonTokenType type;
    };
    static constexpr Literal kLiterals[] = {
        {"true", JsonTokenType::True},
        {"false", JsonTokenType::False},
        {"null", JsonTokenType::Null},
    };

    for (const Literal& literal : kLiterals) {
        if (src_.substr(pos_, literal.text.size()) != literal.text) continue;
        pos_ += literal.text.size();
        column_ += literal.text.size();
        JsonToken token;
        token.type = literal.type;
        token.text = src_.substr(start, literal.text.size());
        token.offset = start;
        token.line = start_line;
        token.column = start_column;
        return Result<JsonToken>(token);
    }
    error_ = Diagnostic{start, start_line, start_column};
    return Result<JsonToken>(Unexpected<ErrorCode>(ErrorCode::ParseError));
}

Result<std::string> unescape_json_string(std::string_view token_text) {
    if (token_text.size() < 2 || token_text.front() != '"' || token_text.back() != '"') {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::size_t end = token_text.size() - 1;
    std::string out;
    out.reserve(token_text.size() - 2);

    std::size_t i = 1;
    while (i < end) {
        const char c = token_text[i];
        if (c != '\\') {
            out.push_back(c);  // UTF-8 多字节原样透传
            ++i;
            continue;
        }
        if (i + 1 >= end) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        switch (token_text[i + 1]) {
            case '"':
                out.push_back('"');
                i += 2;
                break;
            case '\\':
                out.push_back('\\');
                i += 2;
                break;
            case '/':
                out.push_back('/');
                i += 2;
                break;
            case 'b':
                out.push_back('\b');
                i += 2;
                break;
            case 'f':
                out.push_back('\f');
                i += 2;
                break;
            case 'n':
                out.push_back('\n');
                i += 2;
                break;
            case 'r':
                out.push_back('\r');
                i += 2;
                break;
            case 't':
                out.push_back('\t');
                i += 2;
                break;
            case 'u': {
                const auto read_hex4 = [&](std::size_t at, char32_t& value) {
                    if (at + 4 > end) return false;  // 4 个 hex 必须都在闭合引号之前
                    value = 0;
                    for (std::size_t k = 0; k < 4; ++k) {
                        const char h = token_text[at + k];
                        if (!is_hex_digit(h)) return false;
                        value = value * 16 + static_cast<char32_t>(hex_value(h));
                    }
                    return true;
                };
                char32_t cp = 0;
                if (!read_hex4(i + 2, cp)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
                i += 6;
                if (cp >= 0xD800 && cp <= 0xDBFF) {
                    // 高代理：必须紧跟低代理 \uDC00–\uDFFF，否则是孤立代理（非法 UTF-8）。
                    if (i + 1 >= end || token_text[i] != '\\' || token_text[i + 1] != 'u') {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    char32_t low = 0;
                    if (!read_hex4(i + 2, low)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    if (low < 0xDC00 || low > 0xDFFF) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    i += 6;
                } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                util::append(out, cp);
                break;
            }
            default:
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    return out;
}

}  // namespace termchart::ingest
