#include "termchart/ingest/type_infer/missing_detect.hpp"

#include <array>
#include <cstdint>
#include <string_view>

#include "termchart/ingest/utils/str_helpers.hpp"
#include "termchart/ingest/utils/string_trim.hpp"

namespace termchart::ingest {
namespace {

struct Builtin {
    std::string_view token;
    std::uint64_t hash;
};

// 编译期预散列：运行时只有 hash 比较，没有字符串构造。
constexpr std::array<Builtin, 8> kBuiltins{{
    {"na", detail::fnv1a64_lower("na")},
    {"nan", detail::fnv1a64_lower("nan")},
    {"null", detail::fnv1a64_lower("null")},
    {"nil", detail::fnv1a64_lower("nil")},
    {"n/a", detail::fnv1a64_lower("n/a")},
    {"<na>", detail::fnv1a64_lower("<na>")},
    {"-", detail::fnv1a64_lower("-")},
    {"none", detail::fnv1a64_lower("none")},
}};

[[nodiscard]] bool matches(std::string_view text, const Builtin& builtin) noexcept {
    if (text.size() != builtin.token.size()) return false;
    return equals_ignore_case(text, builtin.token);
}

}  // namespace

bool is_missing(std::string_view text, const MissingOptions& options) noexcept {
    const std::string_view trimmed = trim(text);
    if (trimmed.empty()) return options.empty_is_missing;
    if (!options.builtins_enabled) return false;

    const std::uint64_t hash = detail::fnv1a64_lower(trimmed);
    for (const Builtin& builtin : kBuiltins) {
        if (hash == builtin.hash && matches(trimmed, builtin)) return true;
    }
    for (const std::string& token : options.extra_tokens) {
        if (hash != detail::fnv1a64_lower(token)) continue;
        if (equals_ignore_case(trimmed, token)) return true;
    }
    return false;
}

}  // namespace termchart::ingest
