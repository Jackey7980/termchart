// ingest/parsers/json_lexer.hpp —— JSON token 分词器（L3）
// 从 L01_io 迁入：IO 层只负责字节读写，词法/解析语义归 ingest。
//
// 只分词，不建树：结构（对象/数组的装配）由上层适配器负责。与 io/json.hpp 的关系是
// 「同一份语法、两个消费粒度」——json.hpp 直接交付 JsonValue，本文件交付 token 流，
// 供需要自定义装配（列式、流式、只取部分字段）的调用方使用。
//
// 明确不支持（避免"以为支持"）：
//   ⛔ 跨 Chunk 续接：本类要求整段 source 在构造时给全。JSON 的字符串转义与数字
//      前缀判定跨块代价高，而 JSON 文档普遍小于 CSV，先做拉取式。
//   ⛔ 注释、尾逗号、单引号字符串、NaN/Infinity。
//
// 深度：'[' / '{' 计一层，超过 max_depth 直接返回 OutOfRange（防 [[[[[... 打爆调用栈，
// 本类不递归、无栈，但下游装配器可能递归，限额必须在这里就守住）。
#ifndef TERMCHART_INGEST_JSON_LEXER_HPP
#define TERMCHART_INGEST_JSON_LEXER_HPP

#include <cstddef>
#include <string>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::ingest {

enum class JsonTokenType : unsigned char {
    End = 0,     // 输入结束（next() 反复调用会一直返回它）
    LBrace,      // {
    RBrace,      // }
    LBracket,    // [
    RBracket,    // ]
    Colon,       // :
    Comma,       // ,
    String,      // "..."（text 含两侧引号，未反转义）
    Number,      // 数字字面量原文
    True,        // true
    False,       // false
    Null,        // null
};

struct JsonToken {
    JsonTokenType type = JsonTokenType::End;
    std::string_view text;   // 原文切片；指向构造时给的 source
    std::size_t offset = 0;  // 首字节偏移
    std::size_t line = 1;    // 1 起
    std::size_t column = 1;  // 1 起
};

struct JsonLexerOptions {
    std::size_t max_depth = 64;
};

class TERMCHART_API JsonLexer {
public:
    explicit JsonLexer(std::string_view source, JsonLexerOptions options = {}) noexcept;

    // 取下个 token。语法错误返回 ParseError（行列在 JsonToken 之外，用 last_error()
    // 取更细的诊断：错误位置在出错字节处）。
    [[nodiscard]] Result<JsonToken> next();

    // 当前嵌套深度（左括号数 - 右括号数）。
    [[nodiscard]] std::size_t depth() const noexcept { return depth_; }
    // 最近一次错误的行列与字节偏移。
    struct Diagnostic {
        std::size_t offset = 0;
        std::size_t line = 1;
        std::size_t column = 1;
    };
    [[nodiscard]] const Diagnostic& last_error() const noexcept { return error_; }

private:
    void skip_space() noexcept;
    Result<JsonToken> lex_string();
    Result<JsonToken> lex_number();
    Result<JsonToken> lex_literal();

    std::string_view src_;
    JsonLexerOptions options_;
    std::size_t pos_ = 0;
    std::size_t line_ = 1;
    std::size_t column_ = 1;
    std::size_t depth_ = 0;
    Diagnostic error_;
};

// 把 String token 的原文（含两侧引号）反转义成 UTF-8。
// \uXXXX 代理对在此合成；非法转义 / 非法代理对返回 ParseError。
[[nodiscard]] TERMCHART_API Result<std::string> unescape_json_string(
    std::string_view token_text);

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_JSON_LEXER_HPP
