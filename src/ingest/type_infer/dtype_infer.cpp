#include "termchart/ingest/type_infer/dtype_infer.hpp"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/ingest/type_infer/datetime_parser.hpp"
#include "termchart/ingest/utils/str_helpers.hpp"
#include "termchart/ingest/utils/string_trim.hpp"

namespace termchart::ingest {
namespace {

// 纯状态机：一次扫描同时判定 bool/int/float，不构造 regex、不做分配。
enum class NumberState : std::uint8_t {
    Start,
    Sign,
    IntDigits,
    DotNoDigits,
    FracDigits,
    Exponent,
    ExpSign,
    ExpDigits,
    Invalid,
};

[[nodiscard]] NumberState scan_number(std::string_view text, bool& has_dot,
                                      bool& has_exponent) noexcept {
    NumberState state = NumberState::Start;
    has_dot = false;
    has_exponent = false;
    for (const char c : text) {
        switch (state) {
            case NumberState::Start:
                if (c == '+' || c == '-') state = NumberState::Sign;
                else if (is_ascii_digit(c)) state = NumberState::IntDigits;
                else if (c == '.') { has_dot = true; state = NumberState::DotNoDigits; }
                else return NumberState::Invalid;
                break;
            case NumberState::Sign:
                if (is_ascii_digit(c)) state = NumberState::IntDigits;
                else if (c == '.') { has_dot = true; state = NumberState::DotNoDigits; }
                else return NumberState::Invalid;
                break;
            case NumberState::IntDigits:
                if (is_ascii_digit(c)) break;
                if (c == '.') { has_dot = true; state = NumberState::DotNoDigits; }
                else if (c == 'e' || c == 'E') { has_exponent = true; state = NumberState::Exponent; }
                else return NumberState::Invalid;
                break;
            case NumberState::DotNoDigits:
                if (is_ascii_digit(c)) state = NumberState::FracDigits;
                else return NumberState::Invalid;
                break;
            case NumberState::FracDigits:
                if (is_ascii_digit(c)) break;
                if (c == 'e' || c == 'E') { has_exponent = true; state = NumberState::Exponent; }
                else return NumberState::Invalid;
                break;
            case NumberState::Exponent:
                if (c == '+' || c == '-') state = NumberState::ExpSign;
                else if (is_ascii_digit(c)) state = NumberState::ExpDigits;
                else return NumberState::Invalid;
                break;
            case NumberState::ExpSign:
                if (is_ascii_digit(c)) state = NumberState::ExpDigits;
                else return NumberState::Invalid;
                break;
            case NumberState::ExpDigits:
                if (!is_ascii_digit(c)) return NumberState::Invalid;
                break;
            case NumberState::Invalid:
                return NumberState::Invalid;
        }
    }
    if (state == NumberState::IntDigits) return NumberState::IntDigits;
    if (state == NumberState::FracDigits) return NumberState::FracDigits;
    if (state == NumberState::ExpDigits) return NumberState::ExpDigits;
    return NumberState::Invalid;
}

[[nodiscard]] bool is_bool_text(std::string_view text) noexcept {
    // 刻意不把 "1"/"0" 当 bool：数值列里它们太常见，会把整列推断成 String。
    // 显式 schema 指定 Bool 时 parse_bool 仍接受 1/0。
    return equals_ignore_case(text, "true") || equals_ignore_case(text, "false") ||
           equals_ignore_case(text, "yes") || equals_ignore_case(text, "no");
}

[[nodiscard]] bool parse_int(std::string_view text, std::int64_t& out) noexcept {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), out);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

[[nodiscard]] bool parse_double(std::string_view text, double& out) noexcept {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), out);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

[[nodiscard]] bool parse_bool(std::string_view text, bool& out) noexcept {
    if (equals_ignore_case(text, "true") || equals_ignore_case(text, "yes") || text == "1") {
        out = true;
        return true;
    }
    if (equals_ignore_case(text, "false") || equals_ignore_case(text, "no") || text == "0") {
        out = false;
        return true;
    }
    return false;
}

 RawDtype merge(RawDtype current, RawDtype next) noexcept {
    if (current == next) return current;
    if (current == RawDtype::Null) return next;
    if (next == RawDtype::Null) return current;
    if (current == RawDtype::Int64 && next == RawDtype::Float64) return RawDtype::Float64;
    if (current == RawDtype::Float64 && next == RawDtype::Int64) return RawDtype::Float64;
    if (current == RawDtype::Bool && next == RawDtype::Int64) return RawDtype::String;
    return RawDtype::String;
}

}  // namespace

RawDtype infer_one(std::string_view text, const InferOptions& options) noexcept {
    const std::string_view s = trim(text);
    if (is_missing(s, options.missing)) return RawDtype::Null;
    if (options.bool_enabled && is_bool_text(s)) return RawDtype::Bool;

    bool has_dot = false;
    bool has_exponent = false;
    const NumberState state = scan_number(s, has_dot, has_exponent);
    if (state == NumberState::IntDigits) {
        std::int64_t value = 0;
        if (parse_int(s, value)) return RawDtype::Int64;
        return RawDtype::String;
    }
    if (state == NumberState::FracDigits || state == NumberState::ExpDigits) {
        double value = 0.0;
        if (parse_double(s, value)) return RawDtype::Float64;
        return RawDtype::String;
    }
    if (options.datetime_enabled && looks_like_datetime(s) &&
        parse_datetime_utc(s).ok) {
        return RawDtype::DateTime;
    }
    return RawDtype::String;
}

RawDtype infer_dtype(const RawColumn& column, const InferOptions& options) {
    RawDtype result = RawDtype::Null;
    const std::size_t count = column.size() < options.sample_rows ? column.size()
                                                                  : options.sample_rows;
    for (std::size_t i = 0; i < count; ++i) {
        if (column.is_null(i)) continue;
        result = merge(result, infer_one(column.text_at(i), options));
        if (result == RawDtype::String) break;  // 已到最宽类型，提前收工
    }
    return result;
}

Status materialize_column(RawColumn& column, RawDtype dtype, const InferOptions& options,
                          bool strict, std::size_t* out_failed) {
    const std::size_t n = column.size();
    std::size_t failed = 0;
    if (dtype == RawDtype::Int64 || dtype == RawDtype::DateTime) {
        RawColumn::Ints values;
        values.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (column.is_null(i)) { values.push_back(std::nullopt); continue; }
            const std::string owned_text = column.text_at(i);
            const std::string_view text = trim(owned_text);
            if (dtype == RawDtype::DateTime) {
                const ParsedDateTime parsed = parse_datetime_utc(text);
                if (!parsed.ok) {
                    if (strict) return ErrorCode::ParseError;
                    ++failed;
                    values.push_back(std::nullopt);
                } else {
                    values.push_back(parsed.millis_utc);
                }
                continue;
            }
            std::int64_t parsed = 0;
            if (!parse_int(text, parsed)) {
                if (strict) return ErrorCode::ParseError;
                ++failed;
                values.push_back(std::nullopt);
            } else {
                values.push_back(parsed);
            }
        }
        if (dtype == RawDtype::DateTime) column.assign_datetimes(std::move(values));
        else column.assign_ints(std::move(values));
    } else if (dtype == RawDtype::Float64) {
        RawColumn::Doubles values;
        values.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (column.is_null(i)) { values.push_back(std::nullopt); continue; }
            double parsed = 0.0;
            const std::string owned_text = column.text_at(i);
            if (!parse_double(trim(owned_text), parsed)) {
                if (strict) return ErrorCode::ParseError;
                ++failed;
                values.push_back(std::nullopt);
            } else {
                values.push_back(parsed);
            }
        }
        column.assign_doubles(std::move(values));
    } else if (dtype == RawDtype::Bool) {
        RawColumn::Bools values;
        values.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (column.is_null(i)) { values.push_back(std::nullopt); continue; }
            bool parsed = false;
            const std::string owned_text = column.text_at(i);
            if (!parse_bool(trim(owned_text), parsed)) {
                if (strict) return ErrorCode::ParseError;
                ++failed;
                values.push_back(std::nullopt);
            } else {
                values.push_back(parsed);
            }
        }
        column.assign_bools(std::move(values));
    } else {
        // String / Null：保留强持有的字符串，不做 typed 转化。
    }
    if (out_failed) *out_failed = failed;
    return ErrorCode::Ok;
}

}  // namespace termchart::ingest
