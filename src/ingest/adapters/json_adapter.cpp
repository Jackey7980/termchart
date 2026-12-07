#include "termchart/ingest/adapters/json_adapter.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace termchart::ingest {
namespace {

using Row = std::vector<std::optional<std::string>>;

[[nodiscard]] std::string stringify(const JsonValue& value) {
    switch (value.type()) {
        case JsonValue::Type::Null: return {};
        case JsonValue::Type::Bool: return value.as_bool() ? "true" : "false";
        case JsonValue::Type::Number: return std::to_string(value.as_number());
        case JsonValue::Type::String: return std::string(value.as_string());
        case JsonValue::Type::Array:
        case JsonValue::Type::Object: {
            std::string out;
            out.push_back(value.is_array() ? '[' : '{');
            if (value.is_array()) {
                for (std::size_t i = 0; i < value.size(); ++i) {
                    if (i) out.push_back(',');
                    out += stringify(value.at(i));
                }
            } else {
                for (const std::string& key : value.keys()) {
                    if (out.size() > 1) out.push_back(',');
                    out.push_back('"');
                    out += key;
                    out += "\":";
                    out += stringify(value.at(key));
                }
            }
            out.push_back(value.is_array() ? ']' : '}');
            return out;
        }
    }
    return {};
}

[[nodiscard]] std::optional<std::string> cell_of(const JsonValue& value) {
    if (value.is_null()) return std::nullopt;
    return stringify(value);
}

[[nodiscard]] bool append_cells(RawTable& table, const Row& cells) {
    std::vector<std::string_view> views;
    views.reserve(cells.size());
    for (const auto& cell : cells) views.push_back(cell ? std::string_view(*cell)
                                                        : std::string_view{});
    if (!table.append_row(std::span<const std::string_view>(views))) return false;
    // 空 view 被当成空串，要把 nullopt 的位置显式改回 null（不经过可变 columns() 入口）。
    for (std::size_t i = 0; i < cells.size(); ++i) {
        if (!cells[i]) {
            const Status st = table.edit_column(i, [&table](RawColumn& column) {
                column.set_null(table.rows() - 1);
                return ErrorCode::Ok;
            });
            if (st != ErrorCode::Ok) return false;
        }
    }
    return true;
}

[[nodiscard]] RawTable build_object_table(const std::vector<const JsonValue*>& objects) {
    std::vector<std::string> keys;
    for (const JsonValue* object : objects) {
        for (const std::string& key : object->keys()) {
            bool found = false;
            for (const std::string& existing : keys) {
                if (existing == key) { found = true; break; }
            }
            if (!found) keys.push_back(key);
        }
    }
    RawTable table;
    if (!table.set_columns(keys)) return RawTable{};
    for (const JsonValue* object : objects) {
        Row cells;
        cells.reserve(keys.size());
        for (const std::string& key : keys) {
            const JsonValue* value = object->find(key);
            cells.push_back(value == nullptr ? std::nullopt : cell_of(*value));
        }
        if (!append_cells(table, cells)) return RawTable{};
    }
    return table;
}

}  // namespace

Result<RawTable> json_to_table(std::string_view source, const JsonAdapterOptions& options) {
    const Result<JsonValue> parsed = parse_json(source);
    if (!parsed.has_value()) return Unexpected<ErrorCode>(parsed.error());
    const JsonValue& root = *parsed;

    if (root.is_array()) {
        std::vector<const JsonValue*> objects;
        for (std::size_t i = 0; i < root.size(); ++i) {
            if (root.at(i).is_object()) objects.push_back(&root.at(i));
        }
        if (!objects.empty()) return build_object_table(objects);

        RawTable table;
        if (!table.set_columns({std::string(options.scalar_column_name)})) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        for (std::size_t i = 0; i < root.size(); ++i) {
            const std::string text = stringify(root.at(i));
            if (!table.append_row(std::span<const std::string_view>(
                    std::array<std::string_view, 1>{text}))) {
                return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
            }
        }
        return table;
    }
    if (root.is_object()) {
        return build_object_table(std::vector<const JsonValue*>{&root});
    }
    RawTable table;
    if (!table.set_columns({std::string(options.scalar_column_name)})) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::string text = stringify(root);
    if (!table.append_row(std::span<const std::string_view>(
            std::array<std::string_view, 1>{text}))) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    return table;
}

}  // namespace termchart::ingest
