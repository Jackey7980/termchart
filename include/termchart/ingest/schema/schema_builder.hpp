// schema_builder —— ingest/schema/schema_builder.hpp —— Fluent schema 构造（L3，纯头）
// ingest/schema/schema_builder.hpp —— Fluent schema 构造（L3，纯头）
#ifndef TERMCHART_INGEST_SCHEMA_SCHEMA_BUILDER_HPP
#define TERMCHART_INGEST_SCHEMA_SCHEMA_BUILDER_HPP

#include <string>
#include <utility>

#include "termchart/ingest/schema/schema_spec.hpp"

namespace termchart::ingest {

class SchemaBuilder {
public:
    SchemaBuilder& add(std::string name, RawDtype dtype, bool nullable = true) {
        spec_.columns.push_back(ColumnSpec{std::move(name), dtype, nullable});
        return *this;
    }
    SchemaBuilder& policy(SchemaPolicy value) {
        spec_.policy = value;
        return *this;
    }
    SchemaBuilder& allow_missing_columns(bool value) {
        spec_.allow_missing_columns = value;
        return *this;
    }
    [[nodiscard]] SchemaSpec build() const { return spec_; }

private:
    SchemaSpec spec_;
};

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_SCHEMA_SCHEMA_BUILDER_HPP
