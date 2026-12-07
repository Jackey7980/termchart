#include "termchart/ingest/type_infer/datetime_parser.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "termchart/ingest/utils/str_helpers.hpp"
#include "termchart/ingest/utils/string_trim.hpp"

namespace termchart::ingest {
namespace {

constexpr std::int64_t kSecondsPerDay = 86400;

// Howard Hinnant 的 days_from_civil：1970-01-01 → 0，纯整数、无第三方库。
constexpr std::int64_t days_from_civil(std::int64_t year, unsigned month,
                                       unsigned day) noexcept {
    year -= month <= 2;
    const std::int64_t era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(year - era * 400);
    const unsigned doy = (153u * (month + (month > 2 ? -3u : 9u)) + 2u) / 5u + day - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

[[nodiscard]] bool digits(std::string_view text, std::size_t count,
                          std::int64_t& out) noexcept {
    if (text.size() < count) return false;
    std::int64_t value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!is_ascii_digit(text[i])) return false;
        value = value * 10 + (text[i] - '0');
    }
    out = value;
    return true;
}

[[nodiscard]] bool days_in_month(std::int64_t year, unsigned month,
                                 unsigned& out) noexcept {
    if (month < 1 || month > 12) return false;
    constexpr unsigned kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    unsigned days = kDays[month - 1];
    if (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) ++days;
    out = days;
    return true;
}

}  // namespace

ParsedDateTime parse_datetime_utc(std::string_view text) noexcept {
    ParsedDateTime result;
    const std::string_view s = trim(text);
    if (s.empty()) return result;

    // epoch：10 位秒 / 13 位毫秒（已经是 UTC）。
    if (s.size() == 10 || s.size() == 13) {
        bool all_digits = true;
        for (const char c : s) all_digits = all_digits && is_ascii_digit(c);
        if (all_digits) {
            std::int64_t value = 0;
            (void)digits(s, s.size(), value);  // all_digits 已保证成功
            result.ok = true;
            result.millis_utc = s.size() == 10 ? value * 1000 : value;
            return result;
        }
    }
    if (s.size() < 10) return result;

    std::int64_t year = 0, month = 0, day = 0;
    if (!digits(s.substr(0, 4), 4, year) || (s[4] != '-' && s[4] != '/')) return result;
    if (!digits(s.substr(5, 2), 2, month) || (s[7] != '-' && s[7] != '/')) return result;
    if (!digits(s.substr(8, 2), 2, day)) return result;
    if (year < 1 || year > 9999) return result;
    unsigned max_day = 0;
    if (!days_in_month(year, static_cast<unsigned>(month), max_day) ||
        day < 1 || day > static_cast<std::int64_t>(max_day)) {
        return result;
    }

    std::int64_t hour = 0, minute = 0, second = 0, millis = 0;
    std::size_t pos = 10;
    if (pos < s.size() && (s[pos] == 'T' || s[pos] == 't' || s[pos] == ' ')) {
        ++pos;
        if (!digits(s.substr(pos), 2, hour) || hour > 23) return result;
        pos += 2;
        if (pos >= s.size() || s[pos] != ':') return result;
        ++pos;
        if (!digits(s.substr(pos), 2, minute) || minute > 59) return result;
        pos += 2;
        if (pos < s.size() && s[pos] == ':') {
            ++pos;
            if (!digits(s.substr(pos), 2, second) || second > 59) return result;
            pos += 2;
            if (pos < s.size() && s[pos] == '.') {
                ++pos;
                std::size_t frac_digits = 0;
                while (pos < s.size() && is_ascii_digit(s[pos]) && frac_digits < 3) {
                    millis = millis * 10 + (s[pos] - '0');
                    ++pos;
                    ++frac_digits;
                }
                while (pos < s.size() && is_ascii_digit(s[pos])) ++pos;  // 亚毫秒截断
                while (frac_digits < 3) {
                    millis *= 10;
                    ++frac_digits;
                }
            }
        }
    }

    // 时区：无信息 = UTC；Z = UTC；±HH:MM 减掉偏移。
    std::int64_t offset_minutes = 0;
    if (pos < s.size() && (s[pos] == 'Z' || s[pos] == 'z')) {
        ++pos;
    } else if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
        const bool negative = s[pos] == '-';
        ++pos;
        std::int64_t offset_hour = 0, offset_minute = 0;
        if (!digits(s.substr(pos), 2, offset_hour) ||
            pos + 2 >= s.size() || s[pos + 2] != ':') {
            return result;  // 不猜无冒号偏移
        }
        pos += 3;
        if (!digits(s.substr(pos), 2, offset_minute)) return result;
        pos += 2;
        if (offset_hour > 23 || offset_minute > 59) return result;
        offset_minutes = offset_hour * 60 + offset_minute;
        if (negative) offset_minutes = -offset_minutes;
    }
    if (pos != s.size()) return result;  // 尾部有多余字符 → 不猜

    const std::int64_t days = days_from_civil(year, static_cast<unsigned>(month),
                                              static_cast<unsigned>(day));
    result.millis_utc = ((days * kSecondsPerDay + hour * 3600 + minute * 60 + second -
                          offset_minutes * 60) * 1000) + millis;
    result.ok = true;
    return result;
}

bool looks_like_datetime(std::string_view text) noexcept {
    const std::string_view s = trim(text);
    if (s.empty()) return false;
    if (s.size() == 10 || s.size() == 13) {
        bool all_digits = true;
        for (const char c : s) all_digits = all_digits && is_ascii_digit(c);
        if (all_digits) return true;
    }
    if (s.size() < 10) return false;
    for (std::size_t i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) {
            if (s[i] != '-' && s[i] != '/') return false;
        } else if (!is_ascii_digit(s[i])) {
            return false;
        }
    }
    return s.size() == 10 || s[10] == 'T' || s[10] == 't' || s[10] == ' ';
}

}  // namespace termchart::ingest
