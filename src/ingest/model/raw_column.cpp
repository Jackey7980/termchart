#include "termchart/ingest/model/raw_column.hpp"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace termchart::ingest {
namespace {

template <class T>
std::string format_number(T value) {
    char buffer[48]{};
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    return result.ec == std::errc{} ? std::string(buffer, result.ptr) : std::string{};
}

}  // namespace

std::size_t RawColumn::size() const noexcept {
    if (typed_) {
        return std::visit([](const auto& values) { return values.size(); }, typed_values_);
    }
    return entries_.size();
}

void RawColumn::reserve(std::size_t rows, std::size_t bytes_hint) {
    if (typed_) return;
    entries_.reserve(rows);
    arena_.reserve(bytes_hint);
}

void RawColumn::resize(std::size_t rows) noexcept {
    if (typed_) {
        std::visit([rows](auto& values) { values.resize(rows); }, typed_values_);
    } else {
        entries_.resize(rows);
    }
}

Status RawColumn::push(std::string_view value) {
    if (typed_) return ErrorCode::NotInitialized;  // 物化后不得再 append
    constexpr auto kMax = static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max());
    if (value.size() > kMax - arena_.size()) return ErrorCode::OutOfRange;

    Entry entry;
    entry.offset = static_cast<std::uint32_t>(arena_.size());
    entry.length = static_cast<std::uint32_t>(value.size());
    entry.valid = true;
    arena_.append(value.data(), value.size());
    entries_.push_back(entry);
    return ErrorCode::Ok;
}

Status RawColumn::push_null() {
    if (typed_) return ErrorCode::NotInitialized;
    Entry entry;
    entry.offset = static_cast<std::uint32_t>(arena_.size());
    entry.length = 0;
    entry.valid = false;
    entries_.push_back(entry);
    return ErrorCode::Ok;
}

void RawColumn::set_null(std::size_t index) noexcept {
    if (!typed_) {
        if (index < entries_.size()) entries_[index].valid = false;
        return;
    }
    std::visit([index](auto& values) {
        if (index < values.size()) values[index].reset();
    }, typed_values_);
}

void RawColumn::release_arena() noexcept {
    arena_.clear();
    arena_.shrink_to_fit();
    entries_.clear();
    entries_.shrink_to_fit();
}

void RawColumn::assign(RawDtype dtype, Strings strings) {
    dtype_ = dtype;
    typed_ = false;
    release_arena();
    entries_.reserve(strings.size());
    for (const auto& cell : strings) {
        if (cell) (void)push(*cell);
        else {
            Entry entry;
            entry.offset = static_cast<std::uint32_t>(arena_.size());
            entry.length = 0;
            entry.valid = false;
            entries_.push_back(entry);
        }
    }
}

void RawColumn::assign_ints(Ints values) {
    dtype_ = RawDtype::Int64;
    typed_values_ = std::move(values);
    release_arena();
    typed_ = true;
}

void RawColumn::assign_datetimes(Ints values) {
    dtype_ = RawDtype::DateTime;
    typed_values_ = std::move(values);
    release_arena();
    typed_ = true;
}

void RawColumn::assign_doubles(Doubles values) {
    dtype_ = RawDtype::Float64;
    typed_values_ = std::move(values);
    release_arena();
    typed_ = true;
}

void RawColumn::assign_bools(Bools values) {
    dtype_ = RawDtype::Bool;
    typed_values_ = std::move(values);
    release_arena();
    typed_ = true;
}

bool RawColumn::is_null(std::size_t index) const noexcept {
    if (typed_) {
        return std::visit(
            [index](const auto& values) { return index >= values.size() || !values[index]; },
            typed_values_);
    }
    return index >= entries_.size() || !entries_[index].valid;
}

std::optional<std::string_view> RawColumn::string_view_at(std::size_t index) const noexcept {
    if (typed_ || index >= entries_.size() || !entries_[index].valid) return std::nullopt;
    const Entry& entry = entries_[index];
    return std::string_view(arena_.data() + entry.offset, entry.length);
}

std::optional<std::string> RawColumn::string_at(std::size_t index) const {
    const auto view = string_view_at(index);
    if (view) return std::string(*view);
    if (typed_ && !is_null(index)) return text_at(index);
    return std::nullopt;
}

std::optional<std::int64_t> RawColumn::int_at(std::size_t index) const noexcept {
    if (dtype_ != RawDtype::Int64 && dtype_ != RawDtype::DateTime) return std::nullopt;
    if (!typed_) return std::nullopt;
    const auto& values = std::get<Ints>(typed_values_);
    if (index >= values.size()) return std::nullopt;
    return values[index];
}

std::optional<double> RawColumn::double_at(std::size_t index) const noexcept {
    if (dtype_ != RawDtype::Float64) return std::nullopt;
    if (!typed_) return std::nullopt;
    const auto& values = std::get<Doubles>(typed_values_);
    if (index >= values.size()) return std::nullopt;
    return values[index];
}

std::optional<bool> RawColumn::bool_at(std::size_t index) const noexcept {
    if (dtype_ != RawDtype::Bool) return std::nullopt;
    if (!typed_) return std::nullopt;
    const auto& values = std::get<Bools>(typed_values_);
    if (index >= values.size()) return std::nullopt;
    return values[index];
}

std::string RawColumn::text_at(std::size_t index) const {
    if (is_null(index)) return {};
    if (!typed_) return std::string(*string_view_at(index));
    return std::visit(
        [index](const auto& values) -> std::string {
            using T = typename std::decay_t<decltype(values)>::value_type;
            const auto& value = values[index];
            if constexpr (std::is_same_v<T, std::optional<std::string>>) {
                return *value;
            } else if constexpr (std::is_same_v<T, std::optional<std::int64_t>>) {
                return format_number(*value);
            } else if constexpr (std::is_same_v<T, std::optional<double>>) {
                return format_number(*value);
            } else {
                return *value ? "true" : "false";
            }
        },
        typed_values_);
}

}  // namespace termchart::ingest
