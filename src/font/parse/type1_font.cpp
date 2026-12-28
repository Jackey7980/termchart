// type1_font.cpp —— Type 1 / CID-keyed Type 1 / Type 42 实现。
#include "src/font/parse/type1_font.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/charstring_vm.hpp"
#include "src/font/parse/glyph_rasterizer.hpp"
#include "termchart/core/error.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::size_t kMaxSourceBytes = 64u * 1024u * 1024u;
constexpr std::size_t kMaxType42Bytes = 64u * 1024u * 1024u;
constexpr std::size_t kMaxSubrsPerFont = 4096;

struct StdEncEntry {
    std::uint16_t code;
    const char* name;
};

constexpr StdEncEntry kStandardEncoding[] = {
    {32, "space"}, {33, "exclam"}, {34, "quotedbl"}, {35, "numbersign"}, {36, "dollar"}, {37, "percent"},
    {38, "ampersand"}, {39, "quoteright"}, {40, "parenleft"}, {41, "parenright"}, {42, "asterisk"}, {43, "plus"},
    {44, "comma"}, {45, "hyphen"}, {46, "period"}, {47, "slash"}, {48, "zero"}, {49, "one"},
    {50, "two"}, {51, "three"}, {52, "four"}, {53, "five"}, {54, "six"}, {55, "seven"},
    {56, "eight"}, {57, "nine"}, {58, "colon"}, {59, "semicolon"}, {60, "less"}, {61, "equal"},
    {62, "greater"}, {63, "question"}, {64, "at"}, {65, "A"}, {66, "B"}, {67, "C"},
    {68, "D"}, {69, "E"}, {70, "F"}, {71, "G"}, {72, "H"}, {73, "I"},
    {74, "J"}, {75, "K"}, {76, "L"}, {77, "M"}, {78, "N"}, {79, "O"},
    {80, "P"}, {81, "Q"}, {82, "R"}, {83, "S"}, {84, "T"}, {85, "U"},
    {86, "V"}, {87, "W"}, {88, "X"}, {89, "Y"}, {90, "Z"}, {91, "bracketleft"},
    {92, "backslash"}, {93, "bracketright"}, {94, "asciicircum"}, {95, "underscore"}, {96, "quoteleft"}, {97, "a"},
    {98, "b"}, {99, "c"}, {100, "d"}, {101, "e"}, {102, "f"}, {103, "g"},
    {104, "h"}, {105, "i"}, {106, "j"}, {107, "k"}, {108, "l"}, {109, "m"},
    {110, "n"}, {111, "o"}, {112, "p"}, {113, "q"}, {114, "r"}, {115, "s"},
    {116, "t"}, {117, "u"}, {118, "v"}, {119, "w"}, {120, "x"}, {121, "y"},
    {122, "z"}, {123, "braceleft"}, {124, "bar"}, {125, "braceright"}, {126, "asciitilde"}, {161, "exclamdown"},
    {162, "cent"}, {163, "sterling"}, {164, "fraction"}, {165, "yen"}, {166, "florin"}, {167, "section"},
    {168, "currency"}, {169, "quotesingle"}, {170, "quotedblleft"}, {171, "guillemotleft"}, {172, "guilsinglleft"}, {173, "guilsinglright"},
    {174, "fi"}, {175, "fl"}, {177, "endash"}, {178, "dagger"}, {179, "daggerdbl"}, {180, "periodcentered"},
    {182, "paragraph"}, {183, "bullet"}, {184, "quotesinglbase"}, {185, "quotedblbase"}, {186, "quotedblright"}, {187, "guillemotright"},
    {188, "ellipsis"}, {189, "perthousand"}, {191, "questiondown"}, {193, "grave"}, {194, "acute"}, {195, "circumflex"},
    {196, "tilde"}, {197, "macron"}, {198, "breve"}, {199, "dotaccent"}, {200, "dieresis"}, {202, "ring"},
    {203, "cedilla"}, {205, "hungarumlaut"}, {206, "ogonek"}, {207, "caron"}, {208, "emdash"}, {225, "AE"},
    {227, "ordfeminine"}, {232, "Lslash"}, {233, "Oslash"}, {234, "OE"}, {235, "ordmasculine"}, {241, "ae"},
    {245, "dotlessi"}, {248, "lslash"}, {249, "oslash"}, {250, "oe"}, {251, "germandbls"},
};

const char* standard_name(std::uint16_t code) noexcept {
    for (const auto& e : kStandardEncoding) {
        if (e.code == code) return e.name;
    }
    return nullptr;
}

bool is_ws(std::uint8_t c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\0';
}

int hex_value(std::uint8_t c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/// Type 1 加密流解密：seed 55665（eexec）或 4330（charstring）。
std::vector<std::uint8_t> decrypt_stream(const std::uint8_t* data, std::size_t size,
                                         std::uint16_t seed) noexcept {
    std::vector<std::uint8_t> out(size);
    std::uint32_t r = seed;
    for (std::size_t i = 0; i < size; ++i) {
        const std::uint32_t c = data[i];
        out[i] = static_cast<std::uint8_t>(c ^ (r >> 8));
        r = ((c + r) * 52845u + 22719u) & 0xFFFFu;
    }
    return out;
}

struct SplitParts {
    std::vector<std::uint8_t> ascii{};
    std::vector<std::uint8_t> eexec_cipher{};
    bool has_eexec = false;
    bool pfb = false;
};

/// PFB 0x80 分段容器校验 + 拆出 ASCII/binary 段。
bool parse_pfb(const std::uint8_t* data, std::size_t size, SplitParts& out) noexcept {
    std::size_t off = 0;
    bool seen_eof = false;
    while (off < size) {
        if (size - off < 2 || data[off] != 0x80) return false;
        const std::uint8_t type = data[off + 1];
        if (type == 3) {
            seen_eof = true;
            break;
        }
        if (type != 1 && type != 2) return false;
        if (size - off < 6) return false;
        const std::uint32_t len = static_cast<std::uint32_t>(data[off + 2]) |
                                  (static_cast<std::uint32_t>(data[off + 3]) << 8) |
                                  (static_cast<std::uint32_t>(data[off + 4]) << 16) |
                                  (static_cast<std::uint32_t>(data[off + 5]) << 24);
        if (static_cast<std::size_t>(len) > size - off - 6) return false;
        auto& dst = (type == 1) ? out.ascii : out.eexec_cipher;
        if (dst.size() + static_cast<std::size_t>(len) > kMaxSourceBytes) return false;
        dst.insert(dst.end(), data + off + 6, data + off + 6 + len);
        off += 6 + static_cast<std::size_t>(len);
        if (type == 2) out.has_eexec = true;
    }
    (void)seen_eof;  // EOF 段缺失时容忍（部分工具省略）。
    out.pfb = true;
    return !out.ascii.empty();
}

struct PsToken {
    enum class Kind {
        End, Int, Real, Name, String, HexString, Keyword, LBracket, RBracket, LAngle, RAngle, LBrace, RBrace
    };
    Kind kind = Kind::End;
    std::int64_t ival = 0;
    double rval = 0.0;
    std::string text{};
    std::vector<std::uint8_t> bytes{};
    bool is_number() const noexcept { return kind == Kind::Int || kind == Kind::Real; }
    double number() const noexcept {
        return kind == Kind::Int ? static_cast<double>(ival) : rval;
    }
};

/// PostScript 词法扫描器（带 RD/-| 二进制读取）。
class PsScanner {
public:
    PsScanner(const std::uint8_t* data, std::size_t size) noexcept : d_(data), n_(size) {}

    bool next(PsToken& t) noexcept {
        skip_ws();
        t = PsToken{};
        if (p_ >= n_) {
            t.kind = PsToken::Kind::End;
            return true;
        }
        const std::uint8_t c = d_[p_];
        if (c == '/') {
            ++p_;
            std::string name;
            while (p_ < n_ && !is_delim(d_[p_]) && !is_ws(d_[p_])) name.push_back(static_cast<char>(d_[p_++]));
            if (name.empty()) return false;
            t.kind = PsToken::Kind::Name;
            t.text = std::move(name);
            return true;
        }
        if (c == '(') return read_literal_string(t);
        if (c == '<') {
            if (p_ + 1 < n_ && d_[p_ + 1] == '<') {
                p_ += 2;
                t.kind = PsToken::Kind::LAngle;
                return true;
            }
            return read_hex_string(t);
        }
        if (c == '>') {
            if (p_ + 1 < n_ && d_[p_ + 1] == '>') {
                p_ += 2;
                t.kind = PsToken::Kind::RAngle;
                return true;
            }
            return false;
        }
        if (c == '[') { ++p_; t.kind = PsToken::Kind::LBracket; return true; }
        if (c == ']') { ++p_; t.kind = PsToken::Kind::RBracket; return true; }
        if (c == '{') { ++p_; t.kind = PsToken::Kind::LBrace; return true; }
        if (c == '}') { ++p_; t.kind = PsToken::Kind::RBrace; return true; }
        if (c == ')' || c == '>') return false;
        if (is_number_start(c)) {
            if (try_read_number(t)) return true;
            // 不是数字：回退为关键字（例如 "-|"）。
        }
        // 关键字。
        const std::size_t start = p_;
        while (p_ < n_ && !is_delim(d_[p_]) && !is_ws(d_[p_])) ++p_;
        if (p_ == start) return false;
        t.kind = PsToken::Kind::Keyword;
        t.text.assign(reinterpret_cast<const char*>(d_ + start), p_ - start);
        return true;
    }

    /// 在 RD / -| 之后读取 len 字节：跳过单个空白（CRLF 算一个）。
    bool read_binary(std::size_t len, std::vector<std::uint8_t>& out) noexcept {
        if (p_ < n_) {
            const std::uint8_t c = d_[p_];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f') {
                ++p_;
                if (c == '\r' && p_ < n_ && d_[p_] == '\n') ++p_;
            }
        }
        if (len > n_ - p_) return false;
        out.assign(d_ + p_, d_ + p_ + len);
        p_ += len;
        return true;
    }

private:
    static bool is_delim(std::uint8_t c) noexcept {
        return c == '(' || c == ')' || c == '<' || c == '>' || c == '[' || c == ']' || c == '{' ||
               c == '}' || c == '/' || c == '%';
    }
    static bool is_number_start(std::uint8_t c) noexcept {
        return (c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.';
    }
    void skip_ws() noexcept {
        while (p_ < n_) {
            const std::uint8_t c = d_[p_];
            if (is_ws(c)) {
                ++p_;
                continue;
            }
            if (c == '%') {
                while (p_ < n_ && d_[p_] != '\n' && d_[p_] != '\r') ++p_;
                continue;
            }
            break;
        }
    }
    bool try_read_number(PsToken& t) noexcept {
        const std::size_t start = p_;
        std::size_t q = p_;
        bool has_dot = false;
        if (q < n_ && (d_[q] == '+' || d_[q] == '-')) {
            // "-|" 等符号不是数字。
            if (q + 1 < n_ && !(d_[q + 1] >= '0' && d_[q + 1] <= '9') && d_[q + 1] != '.') return false;
            ++q;
        }
        std::size_t digits = 0;
        while (q < n_ && d_[q] >= '0' && d_[q] <= '9') { ++q; ++digits; }
        if (q < n_ && d_[q] == '.') {
            has_dot = true;
            ++q;
            while (q < n_ && d_[q] >= '0' && d_[q] <= '9') { ++q; ++digits; }
        }
        if (digits == 0) return false;
        if (q < n_ && (d_[q] == 'e' || d_[q] == 'E')) {
            std::size_t e = q + 1;
            if (e < n_ && (d_[e] == '+' || d_[e] == '-')) ++e;
            std::size_t ed = 0;
            while (e < n_ && d_[e] >= '0' && d_[e] <= '9') { ++e; ++ed; }
            if (ed > 0) {
                has_dot = true;
                q = e;
            }
        }
        if (q < n_ && !is_delim(d_[q]) && !is_ws(d_[q])) return false;
        std::string num(reinterpret_cast<const char*>(d_ + start), q - start);
        p_ = q;
        if (!has_dot) {
            errno = 0;
            char* endp = nullptr;
            const long long v = std::strtoll(num.c_str(), &endp, 10);
            if (errno == 0 && endp != nullptr && *endp == '\0') {
                t.kind = PsToken::Kind::Int;
                t.ival = static_cast<std::int64_t>(v);
                return true;
            }
        }
        char* endp = nullptr;
        const double v = std::strtod(num.c_str(), &endp);
        if (endp == nullptr || *endp != '\0') return false;
        t.kind = PsToken::Kind::Real;
        t.rval = v;
        return true;
    }
    bool read_literal_string(PsToken& t) noexcept {
        ++p_;  // '('
        std::vector<std::uint8_t> out;
        int depth = 1;
        while (p_ < n_) {
            const std::uint8_t c = d_[p_++];
            if (c == '(') {
                ++depth;
                out.push_back(c);
            } else if (c == ')') {
                --depth;
                if (depth == 0) {
                    t.kind = PsToken::Kind::String;
                    t.bytes = std::move(out);
                    return true;
                }
                out.push_back(c);
            } else if (c == '\\') {
                if (p_ >= n_) return false;
                const std::uint8_t e = d_[p_++];
                switch (e) {
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case '(': out.push_back('('); break;
                    case ')': out.push_back(')'); break;
                    case '\\': out.push_back('\\'); break;
                    case '\r':
                        if (p_ < n_ && d_[p_] == '\n') ++p_;
                        break;
                    case '\n': break;
                    default:
                        if (e >= '0' && e <= '7') {
                            int v = e - '0';
                            for (int k = 0; k < 2 && p_ < n_ && d_[p_] >= '0' && d_[p_] <= '7'; ++k) {
                                v = v * 8 + (d_[p_++] - '0');
                            }
                            out.push_back(static_cast<std::uint8_t>(v & 0xFF));
                        } else {
                            out.push_back(e);
                        }
                        break;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;  // 未闭合
    }
    bool read_hex_string(PsToken& t) noexcept {
        ++p_;  // '<'
        std::vector<std::uint8_t> out;
        int hi = -1;
        while (p_ < n_) {
            const std::uint8_t c = d_[p_++];
            if (c == '>') {
                if (hi >= 0) {
                    out.push_back(static_cast<std::uint8_t>(hi << 4));
                }
                t.kind = PsToken::Kind::HexString;
                t.bytes = std::move(out);
                return true;
            }
            if (is_ws(c)) continue;
            const int v = hex_value(c);
            if (v < 0) return false;
            if (hi < 0) {
                hi = v;
            } else {
                out.push_back(static_cast<std::uint8_t>((hi << 4) | v));
                hi = -1;
            }
        }
        return false;  // 未闭合
    }

    const std::uint8_t* d_;
    std::size_t n_;
    std::size_t p_ = 0;
};

/// 带回退的 token 流，供字典解析使用。
class TokenStream {
public:
    TokenStream(const std::uint8_t* d, std::size_t n) noexcept : sc_(d, n) {}
    bool next(PsToken& t) noexcept {
        if (has_pending_) {
            t = pending_;
            has_pending_ = false;
            return true;
        }
        return sc_.next(t);
    }
    void push(const PsToken& t) noexcept {
        pending_ = t;
        has_pending_ = true;
    }
    bool read_binary(std::size_t len, std::vector<std::uint8_t>& out) noexcept {
        return sc_.read_binary(len, out);
    }

private:
    PsScanner sc_;
    PsToken pending_{};
    bool has_pending_ = false;
};

}  // namespace

Result<std::vector<std::uint8_t>> extract_type42_sfnts(const std::uint8_t* data,
                                                       std::size_t size) noexcept {
    if (data == nullptr || size == 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    if (size > kMaxType42Bytes) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    PsScanner sc(data, size);
    std::vector<std::uint8_t> sfnt;
    bool found = false;
    PsToken t;
    while (true) {
        if (!sc.next(t)) {
            // 未见到 /sfnts 就被二进制字节打断（典型是 Type 1 的 PFB 二进制段或
            // PFA 的 eexec 密文）：这不是 Type 42，返回 Unsupported 哨兵让调用方
            // 继续尝试 Type 1。注意这里的语义方向：Unsupported = 回退，ParseError = 终止。
            if (!found) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
            break;
        }
        if (t.kind == PsToken::Kind::End) break;
        if (t.kind != PsToken::Kind::Name || t.text != "sfnts") continue;
        PsToken v;
        if (!sc.next(v)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        if (v.kind == PsToken::Kind::LBracket) {
            while (true) {
                PsToken elem;
                if (!sc.next(elem)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
                if (elem.kind == PsToken::Kind::RBracket) break;
                if (elem.kind != PsToken::Kind::HexString && elem.kind != PsToken::Kind::String) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                if (sfnt.size() + elem.bytes.size() > kMaxType42Bytes) {
                    return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
                }
                sfnt.insert(sfnt.end(), elem.bytes.begin(), elem.bytes.end());
            }
            found = true;
            break;
        }
        if (v.kind == PsToken::Kind::HexString || v.kind == PsToken::Kind::String) {
            if (v.bytes.size() > kMaxType42Bytes) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            sfnt = std::move(v.bytes);
            found = true;
            break;
        }
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    // 整个程序里没有 /sfnts：同样不是 Type 42，回退哨兵。
    if (!found) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (sfnt.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    // 必须像 sfnt 或 TTC 容器。
    const bool sfnt_magic = sfnt.size() >= 4 &&
                            ((sfnt[0] == 0x00 && sfnt[1] == 0x01 && sfnt[2] == 0x00 && sfnt[3] == 0x00) ||
                             (sfnt[0] == 't' && sfnt[1] == 'r' && sfnt[2] == 'u' && sfnt[3] == 'e') ||
                             (sfnt[0] == 'O' && sfnt[1] == 'T' && sfnt[2] == 'T' && sfnt[3] == 'O') ||
                             (sfnt[0] == 't' && sfnt[1] == 't' && sfnt[2] == 'c' && sfnt[3] == 'f'));
    if (!sfnt_magic) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    return sfnt;
}

namespace {

using Kind = PsToken::Kind;

struct RawGlyph {
    std::string name{};
    std::vector<std::uint8_t> raw{};
};
struct RawSubfont {
    int len_iv = -1;  // -1 = 未显式设置
    std::vector<std::vector<std::uint8_t>> subrs{};
    std::array<double, 6> matrix{0.001, 0.0, 0.0, 0.001, 0.0, 0.0};
    bool has_matrix = false;
};
struct EncodingPair {
    std::uint16_t code = 0;
    std::string name{};
};
struct ParsedFont {
    std::string font_name{};
    std::string family_name{};
    std::string encoding_name{};
    bool encoding_is_named = false;
    bool encoding_is_array = false;
    std::vector<EncodingPair> encoding_pairs{};
    bool has_matrix = false;
    std::array<double, 6> matrix{0.001, 0.0, 0.0, 0.001, 0.0, 0.0};
    bool has_bbox = false;
    std::array<double, 6> bbox{0, -200, 1000, 800};
    int font_type = 0;
    bool cid_keyed = false;
    bool len_iv_set = false;
    int len_iv = 4;
    std::vector<std::vector<std::uint8_t>> subrs{};
    bool has_subrs = false;
    bool has_charstrings = false;
    std::vector<RawGlyph> glyphs{};
    std::vector<RawSubfont> subfonts{};
    bool has_fd_array = false;
    bool has_fd_select_array = false;
    std::vector<int> fd_select_list{};
    int default_fd = 0;
    ErrorCode error = ErrorCode::Ok;
};

bool read_name_or_string(TokenStream& ts, std::string& out) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    if (t.kind == Kind::Name) {
        out = t.text;
        return true;
    }
    if (t.kind == Kind::String) {
        out.assign(reinterpret_cast<const char*>(t.bytes.data()), t.bytes.size());
        return true;
    }
    ts.push(t);
    return false;
}

bool read_int_token(TokenStream& ts, std::int64_t& out) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    if (t.kind != Kind::Int) {
        ts.push(t);
        return false;
    }
    out = t.ival;
    return true;
}

bool read_array_numbers(TokenStream& ts, std::vector<double>& out, std::size_t max_count) noexcept {
    PsToken t;
    if (!ts.next(t) || t.kind != Kind::LBracket) return false;
    while (true) {
        PsToken x;
        if (!ts.next(x)) return false;
        if (x.kind == Kind::RBracket) return true;
        if (!x.is_number()) return false;
        out.push_back(x.number());
        if (out.size() > max_count) return false;
    }
}

bool parse_subr_entry(TokenStream& ts, std::vector<std::uint8_t>& raw) noexcept {
    PsToken len_t;
    if (!ts.next(len_t) || len_t.kind != Kind::Int) return false;
    if (len_t.ival < 0 || len_t.ival > static_cast<std::int64_t>(kMaxSourceBytes)) return false;
    PsToken rd;
    if (!ts.next(rd) || rd.kind != Kind::Keyword) return false;
    if (rd.text != "RD" && rd.text != "-|") return false;
    if (!ts.read_binary(static_cast<std::size_t>(len_t.ival), raw)) return false;
    PsToken after;
    if (ts.next(after)) {
        if (!(after.kind == Kind::Keyword &&
              (after.text == "NP" || after.text == "|-" || after.text == "|"))) {
            ts.push(after);
        }
    }
    return true;
}

bool parse_subrs_body(TokenStream& ts, std::vector<std::vector<std::uint8_t>>& out) noexcept {
    PsToken n_t;
    if (!ts.next(n_t) || n_t.kind != Kind::Int) return false;
    if (n_t.ival < 0 || n_t.ival > static_cast<std::int64_t>(kMaxSubrsPerFont)) return false;
    const std::size_t count = static_cast<std::size_t>(n_t.ival);
    PsToken peek;
    if (ts.next(peek)) {
        if (!(peek.kind == Kind::Keyword && peek.text == "array")) ts.push(peek);
    }
    out.assign(count, {});
    if (count == 0) return true;
    std::vector<bool> got(count, false);
    std::size_t assigned = 0;
    while (assigned < count) {
        PsToken k;
        if (!ts.next(k) || k.kind == Kind::End) return false;
        std::int64_t idx = -1;
        if (k.kind == Kind::Keyword && k.text == "dup") {
            PsToken it;
            if (!ts.next(it) || it.kind != Kind::Int) return false;
            idx = it.ival;
        } else if (k.kind == Kind::Int) {
            idx = k.ival;
        } else if (k.kind == Kind::Keyword &&
                   (k.text == "def" || k.text == "put" || k.text == "end" || k.text == "NP" ||
                    k.text == "readonly")) {
            return false;
        } else {
            continue;
        }
        if (idx < 0 || static_cast<std::size_t>(idx) >= count) return false;
        const std::size_t cur = static_cast<std::size_t>(idx);
        std::vector<std::uint8_t> raw;
        if (!parse_subr_entry(ts, raw)) return false;
        if (got[cur]) return false;
        got[cur] = true;
        out[cur] = std::move(raw);
        ++assigned;
    }
    return true;
}

namespace {

bool parse_fd_dict(TokenStream& ts, const PsToken& first, RawSubfont& sf) noexcept {
    if (first.kind != Kind::LAngle && first.kind != Kind::LBrace) return false;
    int angle_depth = 1;
    while (angle_depth > 0) {
        PsToken t;
        if (!ts.next(t) || t.kind == Kind::End) return false;
        if (t.kind == Kind::LAngle) {
            ++angle_depth;
            continue;
        }
        if (t.kind == Kind::RAngle) {
            --angle_depth;
            continue;
        }
        if (t.kind == Kind::RBrace) continue;
        if (t.kind == Kind::LBrace) {
            ++angle_depth;
            continue;
        }
        if (t.kind != Kind::Name) continue;
        if (t.text == "lenIV") {
            std::int64_t v = 0;
            if (!read_int_token(ts, v)) return false;
            if (v < -1 || v > 64) return false;
            sf.len_iv = static_cast<int>(v);
        } else if (t.text == "Subrs") {
            if (!parse_subrs_body(ts, sf.subrs)) return false;
        } else if (t.text == "FontMatrix") {
            std::vector<double> nums;
            if (!read_array_numbers(ts, nums, 6) || nums.size() != 6) return false;
            for (int i = 0; i < 6; ++i) sf.matrix[static_cast<std::size_t>(i)] = nums[static_cast<std::size_t>(i)];
            sf.has_matrix = true;
        } else if (t.text == "FontName" || t.text == "FamilyName") {
            std::string ignored;
            (void)read_name_or_string(ts, ignored);
        }
    }
    return true;
}

bool parse_fd_array(TokenStream& ts, ParsedFont& pf) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    if (t.kind == Kind::LBracket) {
        while (true) {
            PsToken d;
            if (!ts.next(d) || d.kind == Kind::End) return false;
            if (d.kind == Kind::RBracket) break;
            if (d.kind != Kind::LAngle && d.kind != Kind::LBrace) return false;
            RawSubfont sf;
            if (!parse_fd_dict(ts, d, sf)) return false;
            if (pf.subfonts.size() >= 256) return false;
            pf.subfonts.push_back(std::move(sf));
        }
        pf.has_fd_array = true;
        return true;
    }
    if (t.kind != Kind::Int) return false;
    if (t.ival <= 0 || t.ival > 256) return false;
    const std::size_t count = static_cast<std::size_t>(t.ival);
    PsToken arr;
    if (!ts.next(arr) || arr.kind != Kind::Keyword || arr.text != "array") return false;
    std::vector<RawSubfont> slots(count);
    std::vector<bool> got(count, false);
    std::size_t assigned = 0;
    while (assigned < count) {
        PsToken k;
        if (!ts.next(k) || k.kind == Kind::End) return false;
        std::int64_t idx = -1;
        if (k.kind == Kind::Keyword && k.text == "dup") {
            PsToken it;
            if (!ts.next(it) || it.kind != Kind::Int) return false;
            idx = it.ival;
        } else if (k.kind == Kind::Int) {
            idx = k.ival;
        } else {
            continue;
        }
        if (idx < 0 || static_cast<std::size_t>(idx) >= count) return false;
        PsToken d;
        if (!ts.next(d) || (d.kind != Kind::LAngle && d.kind != Kind::LBrace)) return false;
        RawSubfont sf;
        if (!parse_fd_dict(ts, d, sf)) return false;
        const std::size_t slot = static_cast<std::size_t>(idx);
        if (got[slot]) return false;
        got[slot] = true;
        slots[slot] = std::move(sf);
        ++assigned;
    }
    pf.subfonts = std::move(slots);
    pf.has_fd_array = true;
    return true;
}

bool parse_encoding(TokenStream& ts, ParsedFont& pf) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    if (t.kind == Kind::Name || t.kind == Kind::Keyword) {
        if (t.text == "StandardEncoding" || t.text == "0") {
            pf.encoding_is_named = false;
            pf.encoding_name.clear();
            return true;
        }
        pf.encoding_is_named = true;
        pf.encoding_name = t.text;
        return true;
    }
    if (t.kind == Kind::Int) {
        if (t.ival == 0) {
            pf.encoding_is_named = false;
            pf.encoding_name.clear();
            return true;
        }
        if (t.ival != 256) return false;
        PsToken arr;
        if (!ts.next(arr) || arr.kind != Kind::Keyword || arr.text != "array") return false;
        pf.encoding_is_array = true;
        while (true) {
            PsToken x;
            if (!ts.next(x) || x.kind == Kind::End) return false;
            if (x.kind == Kind::Keyword && x.text == "def") break;
            if (x.kind == Kind::Keyword && x.text == "dup") {
                PsToken c;
                if (!ts.next(c)) return false;
                if (c.kind != Kind::Int) continue;
                PsToken nm;
                if (!ts.next(nm)) return false;
                if (nm.kind != Kind::Name) continue;
                PsToken op;
                if (!ts.next(op) || op.kind == Kind::End) return false;
                if (op.kind == Kind::Keyword && op.text == "put") {
                    if (c.ival < 0 || c.ival > 255) return false;
                    pf.encoding_pairs.push_back({static_cast<std::uint16_t>(c.ival), nm.text});
                }
            }
        }
        return true;
    }
    if (t.kind == Kind::LBracket) {
        pf.encoding_is_array = true;
        std::uint32_t code = 0;
        while (true) {
            PsToken x;
            if (!ts.next(x) || x.kind == Kind::End) return false;
            if (x.kind == Kind::RBracket) break;
            if (x.kind == Kind::Name) {
                if (code < 256) pf.encoding_pairs.push_back({static_cast<std::uint16_t>(code), x.text});
                ++code;
                if (code > 256) return false;
            } else {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool parse_charstrings(TokenStream& ts, ParsedFont& pf) noexcept {
    // 消费 dict 头部直到 begin 或 <<。
    int depth = 0;
    while (true) {
        PsToken t;
        if (!ts.next(t) || t.kind == Kind::End) return false;
        if (t.kind == Kind::Keyword && t.text == "begin") {
            depth = 1;
            break;
        }
        if (t.kind == Kind::LAngle) {
            depth = 1;
            break;
        }
        if (t.kind == Kind::Keyword && (t.text == "def" || t.text == "put")) return false;
        // 允许 dict/dup/数字/名称等前缀 token
    }
    while (depth > 0) {
        PsToken t;
        if (!ts.next(t) || t.kind == Kind::End) return false;
        if (t.kind == Kind::Keyword && t.text == "begin") {
            ++depth;
            continue;
        }
        if (t.kind == Kind::Keyword && t.text == "end") {
            --depth;
            continue;
        }
        if (t.kind == Kind::LAngle) {
            ++depth;
            continue;
        }
        if (t.kind == Kind::RAngle) {
            --depth;
            continue;
        }
        if (t.kind != Kind::Name) continue;
        PsToken len_t;
        if (!ts.next(len_t) || len_t.kind != Kind::Int) return false;
        if (len_t.ival < 0 || len_t.ival > static_cast<std::int64_t>(kMaxSourceBytes)) return false;
        PsToken rd;
        if (!ts.next(rd) || rd.kind != Kind::Keyword || (rd.text != "RD" && rd.text != "-|")) return false;
        std::vector<std::uint8_t> raw;
        if (!ts.read_binary(static_cast<std::size_t>(len_t.ival), raw)) return false;
        PsToken after;
        if (ts.next(after)) {
            if (!(after.kind == Kind::Keyword &&
                  (after.text == "ND" || after.text == "|-" || after.text == "|"))) {
                ts.push(after);
            }
        }
        if (pf.glyphs.size() >= 65535) return false;
        pf.glyphs.push_back({t.text, std::move(raw)});
    }
    pf.has_charstrings = true;
    return true;
}

bool parse_fd_select(TokenStream& ts, ParsedFont& pf) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    if (t.kind == Kind::Int) {
        if (t.ival < 0 || t.ival > 255) return false;
        pf.default_fd = static_cast<int>(t.ival);
        pf.has_fd_select_array = false;
        return true;
    }
    if (t.kind == Kind::LBracket) {
        pf.has_fd_select_array = true;
        while (true) {
            PsToken x;
            if (!ts.next(x) || x.kind == Kind::End) return false;
            if (x.kind == Kind::RBracket) break;
            if (x.kind != Kind::Int) return false;
            if (x.ival < 0 || x.ival > 255) return false;
            if (pf.fd_select_list.size() >= 65535) return false;
            pf.fd_select_list.push_back(static_cast<int>(x.ival));
        }
        return true;
    }
    return false;
}

bool read_paren_numbers(TokenStream& ts, std::vector<double>& out, std::size_t max_count) noexcept {
    PsToken t;
    if (!ts.next(t)) return false;
    bool brace = false;
    if (t.kind == Kind::LBrace) brace = true;
    else if (t.kind != Kind::LBracket) return false;
    while (true) {
        PsToken x;
        if (!ts.next(x)) return false;
        if (brace ? (x.kind == Kind::RBrace) : (x.kind == Kind::RBracket)) return true;
        if (!x.is_number() || out.size() >= max_count) return false;
        out.push_back(x.number());
    }
}

bool skip_balanced(TokenStream& ts, Kind open, Kind close) noexcept {
    int depth = 1;
    while (depth > 0) {
        PsToken x;
        if (!ts.next(x) || x.kind == Kind::End) return false;
        if (x.kind == open) ++depth;
        else if (x.kind == close) --depth;
    }
    return true;
}

/// 跳过 /OtherSubrs 的值（数组或 N array + dup put 形式）；不解释 flex 过程。
bool skip_other_subrs(TokenStream& ts) noexcept {
    PsToken t;
    if (!ts.next(t)) return true;
    if (t.kind == Kind::LBracket) return skip_balanced(ts, Kind::LBracket, Kind::RBracket);
    if (t.kind == Kind::LBrace) return skip_balanced(ts, Kind::LBrace, Kind::RBrace);
    if (t.kind == Kind::LAngle) return skip_balanced(ts, Kind::LAngle, Kind::RAngle);
    if (t.kind != Kind::Int) return true;
    PsToken arr;
    if (!ts.next(arr)) return true;
    if (!(arr.kind == Kind::Keyword && arr.text == "array")) return true;
    while (true) {
        PsToken x;
        if (!ts.next(x)) return true;
        if (x.kind == Kind::End) return true;
        if (x.kind == Kind::Keyword && x.text == "def") return true;
        if (x.kind == Kind::Keyword && x.text == "readonly") continue;
        if (x.kind == Kind::Keyword && x.text == "end") {
            ts.push(x);
            return true;
        }
        if (x.kind == Kind::RAngle || x.kind == Kind::RBracket || x.kind == Kind::RBrace) {
            ts.push(x);
            return true;
        }
        if (x.kind == Kind::LBrace) {
            if (!skip_balanced(ts, Kind::LBrace, Kind::RBrace)) return true;
        } else if (x.kind == Kind::LBracket) {
            if (!skip_balanced(ts, Kind::LBracket, Kind::RBracket)) return true;
        } else if (x.kind == Kind::LAngle) {
            if (!skip_balanced(ts, Kind::LAngle, Kind::RAngle)) return true;
        }
    }
}

/// 解析 Private 字典体：style 0=begin/end，1=<< >>，2={ }。
bool parse_private_body(TokenStream& ts, ParsedFont& pf, int style) noexcept {
    int depth = 1;
    while (depth > 0) {
        PsToken t;
        if (!ts.next(t)) return false;
        if (t.kind == Kind::End) return false;
        if (style == 0) {
            if (t.kind == Kind::Keyword && t.text == "begin") {
                ++depth;
                continue;
            }
            if (t.kind == Kind::Keyword && t.text == "end") {
                --depth;
                continue;
            }
        } else if (style == 1) {
            if (t.kind == Kind::LAngle) {
                ++depth;
                continue;
            }
            if (t.kind == Kind::RAngle) {
                --depth;
                continue;
            }
        } else {
            if (t.kind == Kind::LBrace) {
                ++depth;
                continue;
            }
            if (t.kind == Kind::RBrace) {
                --depth;
                continue;
            }
        }
        if (t.kind != Kind::Name) continue;
        if (t.text == "lenIV") {
            std::int64_t v = 0;
            if (read_int_token(ts, v)) {
                if (v < -1 || v > 64) return false;
                pf.len_iv = static_cast<int>(v);
                pf.len_iv_set = true;
            }
        } else if (t.text == "Subrs") {
            if (!parse_subrs_body(ts, pf.subrs)) return false;
            pf.has_subrs = true;
        } else if (t.text == "OtherSubrs") {
            if (!skip_other_subrs(ts)) return false;
        } else if (t.text == "FontMatrix") {
            std::vector<double> nums;
            if (read_paren_numbers(ts, nums, 6) && nums.size() == 6) {
                for (int i = 0; i < 6; ++i) {
                    pf.matrix[static_cast<std::size_t>(i)] = nums[static_cast<std::size_t>(i)];
                }
                pf.has_matrix = true;
            }
        }
    }
    return true;
}

bool parse_private_after_key(TokenStream& ts, ParsedFont& pf) noexcept {
    PsToken t;
    while (ts.next(t)) {
        if (t.kind == Kind::Int) continue;
        if (t.kind == Kind::Keyword && (t.text == "dict" || t.text == "dup")) continue;
        break;
    }
    if (t.kind == Kind::Keyword && t.text == "begin") {
        return parse_private_body(ts, pf, 0);
    }
    if (t.kind == Kind::LAngle) return parse_private_body(ts, pf, 1);
    if (t.kind == Kind::LBrace) return parse_private_body(ts, pf, 2);
    // /Private N dict def 或 /Private def：空引用，跳过。
    if (!(t.kind == Kind::Keyword && t.text == "def")) ts.push(t);
    return true;
}

/// 扫描一段 PostScript 明文：识别顶层键并尽量宽容（忽略未知键值的 token）。
bool parse_section(const std::uint8_t* data, std::size_t size, ParsedFont& pf) noexcept {
    if (data == nullptr || size == 0) return true;
    TokenStream ts(data, size);
    while (true) {
        PsToken t;
        if (!ts.next(t)) return true;  // 垃圾/尾零解密区：软停止
        if (t.kind == Kind::End) return true;
        if (t.kind != Kind::Name) continue;
        const std::string& key = t.text;
        if (key == "FontName" || key == "FullName") {
            std::string s;
            if (read_name_or_string(ts, s)) {
                if (key == "FontName") pf.font_name = s;
                else if (pf.family_name.empty()) pf.family_name = s;
            }
        } else if (key == "FamilyName") {
            std::string s;
            if (read_name_or_string(ts, s)) pf.family_name = s;
        } else if (key == "CIDFontName") {
            std::string s;
            if (read_name_or_string(ts, s)) pf.font_name = s;
        } else if (key == "FontType" || key == "CIDFontType") {
            std::int64_t v = 0;
            if (read_int_token(ts, v)) {
                if (key == "CIDFontType") {
                    if (v != 0 && v != 2) return false;
                    if (v == 0) pf.cid_keyed = true;
                } else {
                    pf.font_type = static_cast<int>(v);
                }
            }
        } else if (key == "FontMatrix") {
            std::vector<double> nums;
            if (read_paren_numbers(ts, nums, 6) && nums.size() == 6) {
                for (int i = 0; i < 6; ++i) {
                    pf.matrix[static_cast<std::size_t>(i)] = nums[static_cast<std::size_t>(i)];
                }
                pf.has_matrix = true;
            }
        } else if (key == "FontBBox") {
            std::vector<double> nums;
            if (read_paren_numbers(ts, nums, 4) && nums.size() == 4) {
                for (int i = 0; i < 4; ++i) {
                    pf.bbox[static_cast<std::size_t>(i)] = nums[static_cast<std::size_t>(i)];
                }
                pf.has_bbox = true;
            }
        } else if (key == "Encoding") {
            if (!parse_encoding(ts, pf)) return false;
        } else if (key == "Private") {
            if (!parse_private_after_key(ts, pf)) return false;
        } else if (key == "CharStrings") {
            if (!parse_charstrings(ts, pf)) return false;
        } else if (key == "Subrs") {
            if (!parse_subrs_body(ts, pf.subrs)) return false;
            pf.has_subrs = true;
        } else if (key == "lenIV") {
            std::int64_t v = 0;
            if (read_int_token(ts, v)) {
                if (v < -1 || v > 64) return false;
                pf.len_iv = static_cast<int>(v);
                pf.len_iv_set = true;
            }
        } else if (key == "FDArray") {
            if (!parse_fd_array(ts, pf)) return false;
        } else if (key == "FDSelect") {
            if (!parse_fd_select(ts, pf)) return false;
        } else if (key == "OtherSubrs") {
            if (!skip_other_subrs(ts)) return false;
        }
    }
}

/// 在原始字节中查找独立的 eexec 关键字。
bool find_eexec_token(const std::uint8_t* data, std::size_t size, std::size_t& pos) noexcept {
    constexpr std::size_t kLen = 5;
    if (size < kLen) return false;
    for (std::size_t i = 0; i + kLen <= size; ++i) {
        if (data[i] != 'e') continue;
        if (std::memcmp(data + i, "eexec", kLen) != 0) continue;
        const bool left_ok = i == 0 || is_ws(data[i - 1]);
        const bool right_ok = i + kLen == size || is_ws(data[i + kLen]);
        if (left_ok && right_ok) {
            pos = i;
            return true;
        }
    }
    return false;
}

/// PFA 的 eexec 密文以十六进制字符写出；遇非十六进制、非空白字符即结束。
void decode_eexec_hex(const std::uint8_t* data, std::size_t size,
                      std::vector<std::uint8_t>& out) noexcept {
    out.clear();
    int hi = -1;
    for (std::size_t i = 0; i < size; ++i) {
        const std::uint8_t c = data[i];
        if (is_ws(c)) continue;
        const int v = hex_value(c);
        if (v < 0) break;
        if (hi < 0) {
            hi = v;
        } else {
            out.push_back(static_cast<std::uint8_t>((hi << 4) | v));
            hi = -1;
        }
    }
}

ErrorCode parse_type1_program(const std::uint8_t* data, std::size_t size, ParsedFont& pf) noexcept {
    if (data == nullptr || size == 0) return ErrorCode::ParseError;
    if (size > kMaxSourceBytes) return ErrorCode::OutOfRange;
    SplitParts sp;
    if (data[0] == 0x80) {
        if (!parse_pfb(data, size, sp)) return ErrorCode::ParseError;
    } else {
        std::size_t epos = 0;
        if (find_eexec_token(data, size, epos)) {
            sp.ascii.assign(data, data + epos);
            std::size_t p = epos + 5;
            while (p < size && is_ws(data[p])) ++p;
            decode_eexec_hex(data + p, size - p, sp.eexec_cipher);
            sp.has_eexec = true;
        } else {
            sp.ascii.assign(data, data + size);
        }
    }
    if (!parse_section(sp.ascii.data(), sp.ascii.size(), pf)) return ErrorCode::ParseError;
    if (sp.has_eexec && !sp.eexec_cipher.empty()) {
        const std::vector<std::uint8_t> plain =
            decrypt_stream(sp.eexec_cipher.data(), sp.eexec_cipher.size(), 55665u);
        // eexec 明文按规范前有 4 字节随机前缀，解析时跳过。
        const std::size_t skip = plain.size() > 4 ? 4 : plain.size();
        if (!parse_section(plain.data() + skip, plain.size() - skip, pf)) return ErrorCode::ParseError;
    }
    return ErrorCode::Ok;
}

/// 从 /cidNNN 形式的字形名解析 CID。
bool parse_cid_name(const std::string& name, std::uint32_t& cid) noexcept {
    if (name.size() <= 3 || name[0] != 'c' || name[1] != 'i' || name[2] != 'd') return false;
    std::uint32_t v = 0;
    for (std::size_t i = 3; i < name.size(); ++i) {
        const char c = name[i];
        if (c < '0' || c > '9') return false;
        v = v * 10u + static_cast<std::uint32_t>(c - '0');
        if (v > 0x0FFFFFFFu) return false;
    }
    cid = v;
    return true;
}

bool matrix_ok(const std::array<double, 6>& m) noexcept {
    for (double v : m) {
        if (!std::isfinite(v)) return false;
    }
    return m[0] != 0.0 && m[3] != 0.0;
}

}  // namespace

}  // namespace

Type1Backend::Type1Backend(const std::uint8_t* data, std::size_t size) noexcept {
    ParsedFont pf;
    const ErrorCode rc = parse_type1_program(data, size, pf);
    if (rc != ErrorCode::Ok) {
        error_ = rc;
        return;
    }
    if (!pf.has_charstrings || pf.glyphs.empty()) {
        error_ = ErrorCode::ParseError;
        return;
    }
    if (!matrix_ok(pf.matrix)) {
        error_ = ErrorCode::ParseError;
        return;
    }
    cid_keyed_ = pf.cid_keyed;

    // ---- 子字体表 ----
    auto scaled = [](const std::array<double, 6>& m, SubfontData& out) {
        out.a = m[0] * 1000.0;
        out.b = m[1] * 1000.0;
        out.c = m[2] * 1000.0;
        out.d = m[3] * 1000.0;
    };
    if (cid_keyed_) {
        if (!pf.has_fd_array || pf.subfonts.empty()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        subfonts_.reserve(pf.subfonts.size());
        for (const RawSubfont& sf : pf.subfonts) {
            SubfontData sd;
            sd.len_iv = sf.len_iv >= 0 ? sf.len_iv : (pf.len_iv_set ? pf.len_iv : 4);
            sd.subrs = sf.subrs;
            if (sf.has_matrix) {
                if (!matrix_ok(sf.matrix)) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
                scaled(sf.matrix, sd);
            } else {
                scaled(pf.matrix, sd);
            }
            subfonts_.push_back(std::move(sd));
        }
        if (pf.default_fd < 0 || static_cast<std::size_t>(pf.default_fd) >= subfonts_.size()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        default_fd_ = static_cast<std::uint16_t>(pf.default_fd);
    } else {
        SubfontData sd;
        sd.len_iv = pf.len_iv_set ? pf.len_iv : 4;
        sd.subrs = pf.subrs;
        scaled(pf.matrix, sd);
        subfonts_.push_back(std::move(sd));
        default_fd_ = 0;
    }

    // ---- 每个字形所属子字体（CID FDSelect 校验） ----
    const std::size_t glyph_n = pf.glyphs.size();
    std::vector<std::uint16_t> glyph_fd(glyph_n, default_fd_);
    if (cid_keyed_) {
        if (pf.has_fd_select_array) {
            if (pf.fd_select_list.size() != glyph_n) {
                error_ = ErrorCode::ParseError;
                return;
            }
            for (std::size_t i = 0; i < glyph_n; ++i) {
                const int fd = pf.fd_select_list[i];
                if (fd < 0 || static_cast<std::size_t>(fd) >= subfonts_.size()) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
                glyph_fd[i] = static_cast<std::uint16_t>(fd);
            }
        }
    }

    // ---- 字形表 + 名称表 ----
    glyphs_.reserve(glyph_n);
    for (std::size_t i = 0; i < glyph_n; ++i) {
        GlyphEntry ge;
        ge.name = pf.glyphs[i].name;
        ge.raw = pf.glyphs[i].raw;
        ge.subfont = glyph_fd[i];
        std::uint32_t cid = 0;
        ge.cid = parse_cid_name(ge.name, cid) ? cid : static_cast<std::uint32_t>(i);
        glyphs_.push_back(std::move(ge));
        names_.emplace(glyphs_.back().name, static_cast<std::uint16_t>(i));
    }

    // ---- FD 范围表（连续同 fd 合并；构造即保证不重叠） ----
    fd_ranges_.clear();
    for (std::size_t i = 0; i < glyph_n; ++i) {
        if (fd_ranges_.empty() || fd_ranges_.back().fd != glyph_fd[i]) {
            FdRange r;
            r.start = static_cast<std::uint16_t>(i);
            r.end = static_cast<std::uint16_t>(i);
            r.fd = glyph_fd[i];
            fd_ranges_.push_back(r);
        } else {
            fd_ranges_.back().end = static_cast<std::uint16_t>(i);
        }
    }

    // ---- cmap ----
    if (cid_keyed_) {
        for (std::size_t i = 0; i < glyph_n; ++i) {
            const std::uint32_t key = glyphs_[i].cid;
            cmap_.emplace(key, static_cast<std::uint16_t>(i));
        }
    } else {
        auto lookup = [&](const std::string& name, std::uint16_t& gid) -> bool {
            const auto it = names_.find(name);
            if (it == names_.end()) return false;
            gid = it->second;
            return true;
        };
        if (pf.encoding_is_array && !pf.encoding_pairs.empty()) {
            for (const EncodingPair& pair : pf.encoding_pairs) {
                std::uint16_t gid = 0;
                if (lookup(pair.name, gid)) cmap_[pair.code] = gid;
            }
        } else {
            for (const StdEncEntry& e : kStandardEncoding) {
                std::uint16_t gid = 0;
                if (lookup(std::string(e.name), gid)) cmap_.emplace(e.code, gid);
            }
        }
        if (cmap_.empty()) {
            for (std::size_t i = 0; i < glyph_n && i < 256; ++i) {
                cmap_.emplace(static_cast<std::uint32_t>(i), static_cast<std::uint16_t>(i));
            }
        }
    }

    // ---- 行高度量 ----
    double asc = 800.0;
    double desc = -200.0;
    if (pf.has_bbox) {
        const double ur = pf.bbox[3] * subfonts_[0].d;
        const double ll = pf.bbox[1] * subfonts_[0].d;
        if (std::isfinite(ur) && ur > 0.0 && ur < 8000.0) asc = ur;
        if (std::isfinite(ll) && ll < 0.0 && ll > -4000.0) desc = ll;
    }
    ascent_upm_ = asc;
    descent_upm_ = desc;
    upem_ = 1000.0;
    family_ = !pf.family_name.empty() ? pf.family_name
                                       : (!pf.font_name.empty() ? pf.font_name : std::string("Type1"));
    valid_ = true;
    identity_ = next_backend_identity();
}

std::vector<std::uint8_t> Type1Backend::decrypt_charstring(const std::vector<std::uint8_t>& raw,
                                                           int len_iv) noexcept {
    if (raw.empty()) return {};
    if (len_iv < 0) return raw;  // lenIV = -1：CharString 未加密
    const std::vector<std::uint8_t> plain = decrypt_stream(raw.data(), raw.size(), 4330u);
    const std::size_t skip = len_iv > 0 ? static_cast<std::size_t>(len_iv) : 0;
    if (skip >= plain.size()) return {};
    return std::vector<std::uint8_t>(plain.begin() + static_cast<std::ptrdiff_t>(skip), plain.end());
}

namespace {

constexpr std::size_t kType1MaxExecSteps = 200000;
constexpr std::size_t kType1MaxOperandStack = 48;
constexpr int kType1MaxSubrDepth = 16;
constexpr double kType1FlattenTol = 1.0;
constexpr int kType1MaxFlattenDepth = 12;

void flatten_cubic_rec(Point p0, Point p1, Point p2, Point p3, int depth,
                       std::vector<Point>& out) noexcept {
    const double dx = p3.x - p0.x;
    const double dy = p3.y - p0.y;
    const double d1 = std::fabs((p1.x - p3.x) * dy - (p1.y - p3.y) * dx);
    const double d2 = std::fabs((p2.x - p3.x) * dy - (p2.y - p3.y) * dx);
    const double chord = std::sqrt(dx * dx + dy * dy);
    if (depth >= kType1MaxFlattenDepth || (d1 + d2) <= kType1FlattenTol * (chord + 1.0)) {
        out.push_back(p3);
        return;
    }
    const Point p01{(p0.x + p1.x) * 0.5, (p0.y + p1.y) * 0.5};
    const Point p12{(p1.x + p2.x) * 0.5, (p1.y + p2.y) * 0.5};
    const Point p23{(p2.x + p3.x) * 0.5, (p2.y + p3.y) * 0.5};
    const Point p012{(p01.x + p12.x) * 0.5, (p01.y + p12.y) * 0.5};
    const Point p123{(p12.x + p23.x) * 0.5, (p12.y + p23.y) * 0.5};
    const Point p0123{(p012.x + p123.x) * 0.5, (p012.y + p123.y) * 0.5};
    flatten_cubic_rec(p0, p01, p012, p0123, depth + 1, out);
    flatten_cubic_rec(p0123, p123, p23, p3, depth + 1, out);
}

bool point_finite(const Point& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

}  // namespace

void Type1Backend::push_point(std::vector<std::vector<Point>>& out, ExecState& st, double rx,
                              double ry) const noexcept {
    if (st.subfont >= subfonts_.size()) return;
    if (!st.has_contour) {
        out.emplace_back();
        st.has_contour = true;
    }
    const SubfontData& sf = subfonts_[st.subfont];
    const double gx = rx + st.tx;
    const double gy = ry + st.ty;
    out.back().push_back(Point{sf.a * gx + sf.c * gy, -(sf.b * gx + sf.d * gy)});
}

ErrorCode Type1Backend::add_cubic(std::vector<std::vector<Point>>& out, ExecState& st, double dx1,
                                  double dy1, double dx2, double dy2, double dx3,
                                  double dy3) const noexcept {
    if (st.subfont >= subfonts_.size()) return ErrorCode::ParseError;
    const double x0 = st.x;
    const double y0 = st.y;
    if (!st.has_contour) push_point(out, st, x0, y0);
    const double pts_x[4] = {x0, x0 + dx1, x0 + dx1 + dx2, x0 + dx1 + dx2 + dx3};
    const double pts_y[4] = {y0, y0 + dy1, y0 + dy1 + dy2, y0 + dy1 + dy2 + dy3};
    const SubfontData& sf = subfonts_[st.subfont];
    Point p[4];
    for (int i = 0; i < 4; ++i) {
        const double gx = pts_x[i] + st.tx;
        const double gy = pts_y[i] + st.ty;
        p[i] = Point{sf.a * gx + sf.c * gy, -(sf.b * gx + sf.d * gy)};
        if (!point_finite(p[i])) return ErrorCode::ParseError;
    }
    flatten_cubic_rec(p[0], p[1], p[2], p[3], 0, out.back());
    st.x = pts_x[3];
    st.y = pts_y[3];
    return ErrorCode::Ok;
}

const Type1Backend::OutlineData& Type1Backend::outline(std::uint16_t gid) const noexcept {
    const auto it = outline_cache_.find(gid);
    if (it != outline_cache_.end()) return it->second;
    OutlineData od;
    od.done = true;
    if (!valid_) {
        od.error = ErrorCode::ParseError;
        return outline_cache_.emplace(gid, std::move(od)).first->second;
    }
    if (gid >= glyphs_.size()) {
        od.error = ErrorCode::OutOfRange;
        return outline_cache_.emplace(gid, std::move(od)).first->second;
    }
    std::size_t steps = 0;
    std::uint16_t adv = 0;
    std::vector<std::vector<Point>> contours;
    const ErrorCode rc = run_glyph_raw(gid, 0.0, 0.0, contours, &adv, 0, steps);
    od.error = rc;
    if (rc == ErrorCode::Ok) {
        contours.erase(std::remove_if(contours.begin(), contours.end(),
                                      [](const std::vector<Point>& c) { return c.size() < 2; }),
                       contours.end());
        od.advance = adv;
        od.contours = std::move(contours);
    }
    return outline_cache_.emplace(gid, std::move(od)).first->second;
}

ErrorCode Type1Backend::run_glyph_raw(std::uint16_t gid, double tx, double ty,
                                      std::vector<std::vector<Point>>& out,
                                      std::uint16_t* advance_out, int depth,
                                      std::size_t& steps) const noexcept {
    if (depth > kType1MaxSubrDepth) return ErrorCode::ParseError;
    if (gid >= glyphs_.size()) return ErrorCode::OutOfRange;
    const GlyphEntry& ge = glyphs_[gid];
    if (ge.subfont >= subfonts_.size()) return ErrorCode::ParseError;
    if (steps > kType1MaxExecSteps) return ErrorCode::ParseError;
    const std::vector<std::uint8_t> code = decrypt_charstring(ge.raw, subfonts_[ge.subfont].len_iv);
    if (code.empty()) return ErrorCode::Ok;
    ExecState st;
    st.subfont = ge.subfont;
    st.tx = tx;
    st.ty = ty;
    return execute(code, st, out, advance_out, steps, depth);
}

ErrorCode Type1Backend::execute(const std::vector<std::uint8_t>& code, ExecState& st,
                                std::vector<std::vector<Point>>& out,
                                std::uint16_t* advance_out, std::size_t& steps,
                                int depth) const noexcept {
    if (depth > kType1MaxSubrDepth) return ErrorCode::ParseError;
    if (st.subfont >= subfonts_.size()) return ErrorCode::ParseError;
    const SubfontData& sf = subfonts_[st.subfont];

    auto pop_arg = [&]() noexcept -> double {
        if (st.stack.empty()) return 0.0;
        const double v = st.stack.back();
        st.stack.pop_back();
        return v;
    };
    auto push_arg = [&](double v) noexcept -> bool {
        if (st.stack.size() >= kType1MaxOperandStack) return false;
        st.stack.push_back(v);
        return true;
    };
    auto pop_all = [&]() noexcept -> std::vector<double> {
        std::vector<double> v;
        v.swap(st.stack);
        return v;
    };
    // Type 1 的 hlineto/vlineto 实参互替（H,V,H… 或 V,H,V…）。
    auto alternating_lineto = [&](bool start_hori) noexcept -> ErrorCode {
        const std::vector<double> a = pop_all();
        if (a.empty()) return ErrorCode::ParseError;
        if (!st.has_contour) push_point(out, st, st.x, st.y);
        bool hori = start_hori;
        for (double v : a) {
            if (hori) st.x += v;
            else st.y += v;
            push_point(out, st, st.x, st.y);
            hori = !hori;
        }
        return ErrorCode::Ok;
    };
    // hcurveto 段：dxa dxb dyb dyc [dxc?]，曲线增量 (dxa,0),(dxb,dyb),(dxc,dyc)。
    auto do_hcurve = [&](std::size_t& idx, const std::vector<double>& a) noexcept -> ErrorCode {
        if (idx + 4 > a.size()) return ErrorCode::ParseError;
        const double dxa = a[idx];
        const double dxb = a[idx + 1];
        const double dyb = a[idx + 2];
        const double dyc = a[idx + 3];
        idx += 4;
        double dxc = 0.0;
        if (idx + 1 == a.size()) dxc = a[idx++];
        return add_cubic(out, st, dxa, 0.0, dxb, dyb, dxc, dyc);
    };
    // vcurveto 段：dya dxb dyb dxc [dyc?]，曲线增量 (0,dya),(dxb,dyb),(dxc,dyc)。
    auto do_vcurve = [&](std::size_t& idx, const std::vector<double>& a) noexcept -> ErrorCode {
        if (idx + 4 > a.size()) return ErrorCode::ParseError;
        const double dya = a[idx];
        const double dxb = a[idx + 1];
        const double dyb = a[idx + 2];
        const double dxc = a[idx + 3];
        idx += 4;
        double dyc = 0.0;
        if (idx + 1 == a.size()) dyc = a[idx++];
        return add_cubic(out, st, 0.0, dya, dxb, dyb, dxc, dyc);
    };

    std::size_t pos = 0;
    while (pos < code.size()) {
        if (++steps > kType1MaxExecSteps) return ErrorCode::ParseError;
        const std::uint8_t b = code[pos++];

        // ---- 数字 ----
        if (b >= 32 && b <= 246) {
            if (!push_arg(static_cast<double>(b) - 139.0)) return ErrorCode::ParseError;
            continue;
        }
        if (b >= 247 && b <= 250) {
            if (pos >= code.size()) return ErrorCode::ParseError;
            const double v = static_cast<double>((b - 247) * 256 + code[pos++] + 108);
            if (!push_arg(v)) return ErrorCode::ParseError;
            continue;
        }
        if (b >= 251 && b <= 254) {
            if (pos >= code.size()) return ErrorCode::ParseError;
            const double v = -static_cast<double>((b - 251) * 256 + code[pos++] + 108);
            if (!push_arg(v)) return ErrorCode::ParseError;
            continue;
        }
        if (b == 255) {
            if (pos + 4 > code.size()) return ErrorCode::ParseError;
            const std::int32_t v = static_cast<std::int32_t>(
                (static_cast<std::uint32_t>(code[pos]) << 24) |
                (static_cast<std::uint32_t>(code[pos + 1]) << 16) |
                (static_cast<std::uint32_t>(code[pos + 2]) << 8) |
                static_cast<std::uint32_t>(code[pos + 3]));
            pos += 4;
            if (!push_arg(static_cast<double>(v))) return ErrorCode::ParseError;
            continue;
        }

        // ---- 指令 ----
        switch (b) {
        case 1:    // hstem
        case 3:    // vstem
            pop_all();
            break;
        case 4: {  // vmoveto: dy
            const double dy = pop_arg();
            pop_all();
            st.y += dy;
            st.has_contour = false;
            push_point(out, st, st.x, st.y);
            break;
        }
        case 5: {  // rlineto: dx dy
            const std::vector<double> a = pop_all();
            if (a.size() % 2 != 0) return ErrorCode::ParseError;
            if (!st.has_contour) push_point(out, st, st.x, st.y);
            for (std::size_t i = 0; i + 1 < a.size(); i += 2) {
                st.x += a[i];
                st.y += a[i + 1];
                push_point(out, st, st.x, st.y);
            }
            break;
        }
        case 6: {  // hlineto
            const ErrorCode rc = alternating_lineto(true);
            if (rc != ErrorCode::Ok) return rc;
            break;
        }
        case 7: {  // vlineto
            const ErrorCode rc = alternating_lineto(false);
            if (rc != ErrorCode::Ok) return rc;
            break;
        }
        case 8: {  // rrcurveto
            const std::vector<double> a = pop_all();
            if (a.empty() || a.size() % 6 != 0) return ErrorCode::ParseError;
            for (std::size_t i = 0; i + 5 < a.size(); i += 6) {
                const ErrorCode rc = add_cubic(out, st, a[i], a[i + 1], a[i + 2], a[i + 3],
                                               a[i + 4], a[i + 5]);
                if (rc != ErrorCode::Ok) return rc;
            }
            break;
        }
        case 9:    // closepath：光栅填充按轮廓自动闭合，无需显式动作
            pop_all();
            break;
        case 10: { // callsubr：Type 1 操作数为直接下标（无 Type 2 偏置）
            if (st.stack.empty()) return ErrorCode::ParseError;
            const double dv = pop_arg();
            if (!std::isfinite(dv)) return ErrorCode::ParseError;
            const long long idx = static_cast<long long>(std::llround(dv));
            if (idx < 0 || static_cast<std::size_t>(idx) >= sf.subrs.size()) {
                return ErrorCode::ParseError;
            }
            const std::vector<std::uint8_t> sub =
                decrypt_charstring(sf.subrs[static_cast<std::size_t>(idx)], sf.len_iv);
            if (!sub.empty()) {
                const ErrorCode rc = execute(sub, st, out, advance_out, steps, depth + 1);
                if (rc != ErrorCode::Ok) return rc;
            }
            break;
        }
        case 11:   // return
            return ErrorCode::Ok;
        case 13: { // hsbw: sbx wx
            const double wx = pop_arg();
            const double sbx = pop_arg();
            pop_all();
            st.sbx = sbx;
            st.x = sbx;
            st.width_set = true;
            if (advance_out != nullptr) {
                const double adv = wx * sf.a;
                if (!std::isfinite(adv)) return ErrorCode::ParseError;
                const long long av = std::llround(std::fabs(adv));
                *advance_out = static_cast<std::uint16_t>(
                    std::min<long long>(std::max<long long>(av, 0), 65535));
            }
            break;
        }
        case 14:   // endchar
            pop_all();
            return ErrorCode::Ok;
        case 21: { // rmoveto: dx dy
            const double dy = pop_arg();
            const double dx = pop_arg();
            pop_all();
            st.x += dx;
            st.y += dy;
            st.has_contour = false;
            push_point(out, st, st.x, st.y);
            break;
        }
        case 22: { // hmoveto: dx
            const double dx = pop_arg();
            pop_all();
            st.x += dx;
            st.has_contour = false;
            push_point(out, st, st.x, st.y);
            break;
        }
        case 30: { // vhcurveto
            const std::vector<double> a = pop_all();
            if (a.size() < 4) return ErrorCode::ParseError;
            std::size_t idx = 0;
            while (idx < a.size()) {
                ErrorCode rc = do_vcurve(idx, a);
                if (rc != ErrorCode::Ok) return rc;
                if (idx < a.size()) {
                    rc = do_hcurve(idx, a);
                    if (rc != ErrorCode::Ok) return rc;
                }
            }
            break;
        }
        case 31: { // hvcurveto
            const std::vector<double> a = pop_all();
            if (a.size() < 4) return ErrorCode::ParseError;
            std::size_t idx = 0;
            while (idx < a.size()) {
                ErrorCode rc = do_hcurve(idx, a);
                if (rc != ErrorCode::Ok) return rc;
                if (idx < a.size()) {
                    rc = do_vcurve(idx, a);
                    if (rc != ErrorCode::Ok) return rc;
                }
            }
            break;
        }
        case 12: { // escape
            if (pos >= code.size()) return ErrorCode::ParseError;
            const std::uint8_t sub = code[pos++];
            switch (sub) {
            case 0:  // dotsection
            case 1:  // vstem3
            case 2:  // hstem3
            case 7: { // sbw: sbx sby wx wy
                pop_all();
                break;
            }
            case 6: { // seac: asb adx ady bchar achar
                const std::vector<double> a = pop_all();
                if (a.size() != 5) return ErrorCode::ParseError;
                const double asb = a[0];
                const double adx = a[1];
                const double ady = a[2];
                const long long bchar = static_cast<long long>(std::llround(a[3]));
                const long long achar = static_cast<long long>(std::llround(a[4]));
                if (bchar < 0 || bchar > 255 || achar < 0 || achar > 255) {
                    return ErrorCode::ParseError;
                }
                const char* bn = standard_name(static_cast<std::uint16_t>(bchar));
                const char* an = standard_name(static_cast<std::uint16_t>(achar));
                if (bn == nullptr || an == nullptr) return ErrorCode::ParseError;
                const auto bit = names_.find(bn);
                const auto ait = names_.find(an);
                if (bit == names_.end() || ait == names_.end()) return ErrorCode::ParseError;
                const ErrorCode brc =
                    run_glyph_raw(bit->second, 0.0, 0.0, out, nullptr, depth + 1, steps);
                if (brc != ErrorCode::Ok) return brc;
                const double atx = adx + st.sbx - asb;
                const ErrorCode arc =
                    run_glyph_raw(ait->second, atx, ady, out, nullptr, depth + 1, steps);
                if (arc != ErrorCode::Ok) return arc;
                break;
            }
            case 12: { // div
                const double n2 = pop_arg();
                const double n1 = pop_arg();
                if (n2 == 0.0) return ErrorCode::ParseError;
                if (!push_arg(n1 / n2)) return ErrorCode::ParseError;
                break;
            }
            case 16: // callothersubr（flex 等）：显式不支持
                return ErrorCode::Unsupported;
            case 17: // pop：与 callothersubr 配对；未发生 flex 时为空操作
                break;
            case 33: { // setcurrentpoint: x y（绝对坐标）
                const std::vector<double> a = pop_all();
                if (a.size() != 2) return ErrorCode::ParseError;
                st.x = a[0];
                st.y = a[1];
                break;
            }
            default:
                return ErrorCode::Unsupported;
            }
            break;
        }
        default:
            return ErrorCode::Unsupported;
        }
    }
    return ErrorCode::Ok;
}

std::uint16_t Type1Backend::glyph_index(char32_t cp) const noexcept {
    const auto it = cmap_.find(static_cast<std::uint32_t>(cp));
    return it == cmap_.end() ? 0 : it->second;
}

std::uint16_t Type1Backend::advance_units(std::uint16_t glyph) const noexcept {
    if (!valid_) return 0;
    const OutlineData& od = outline(glyph);
    return od.error == ErrorCode::Ok ? od.advance : 0;
}

TtfMetrics Type1Backend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0)) return TtfMetrics{};
    const double s = pixel_size / upem_;
    return TtfMetrics{ascent_upm_ * s, descent_upm_ * s, 0.0};
}

Result<TtfGlyph> Type1Backend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> Type1Backend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    const std::uint64_t key = (static_cast<std::uint64_t>(gid) << 32) |
                              static_cast<std::uint64_t>(
                                  static_cast<std::uint32_t>(pixel_size * 4.0 + 0.5));
    const auto cached = bitmap_cache_.find(key);
    if (cached != bitmap_cache_.end()) return cached->second;
    const OutlineData& od = outline(gid);
    if (od.error != ErrorCode::Ok) return Unexpected<ErrorCode>(od.error);
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    const double advance_px = static_cast<double>(od.advance) * s;
    auto raster = rasterize_contours(od.contours, s > 0.0 ? s : 1.0, advance_px);
    if (!raster) return raster;
    bitmap_cache_[key] = *raster;
    return *raster;
}

Result<GlyphOutline> Type1Backend::glyph_outline(char32_t cp, double pixel_size) const noexcept {
    return glyph_outline_id(glyph_index(cp), pixel_size);
}

Result<GlyphOutline> Type1Backend::glyph_outline_id(std::uint16_t gid,
                                                    double pixel_size) const noexcept {
    const OutlineData& od = outline(gid);
    if (od.error != ErrorCode::Ok) return Unexpected<ErrorCode>(od.error);
    GlyphOutline out;
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    out.advance_x = static_cast<double>(od.advance) * s;
    out.contours = od.contours;
    for (auto& contour : out.contours) {
        for (Point& p : contour) {
            p.x *= s;
            p.y *= s;
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
