#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ddg {

enum class FieldType { Int, Float, Bool, String, Enum, Date, Object };

// Single source of truth mapping config JSON type names to FieldType,
// shared by Config (validation) and Generator (value generation): adding a
// type means adding one entry here, one branch in Config::parseField, and
// one branch in DataGenerator::generateField.
inline constexpr std::array<std::pair<std::string_view, FieldType>, 7> kFieldTypesByName = {{
    {"int", FieldType::Int},
    {"float", FieldType::Float},
    {"bool", FieldType::Bool},
    {"string", FieldType::String},
    {"enum", FieldType::Enum},
    {"date", FieldType::Date},
    {"object", FieldType::Object},
}};

inline std::optional<FieldType> parseFieldType(const std::string& name) {
    for (const auto& [typeName, type] : kFieldTypesByName) {
        if (name == typeName) return type;
    }
    return std::nullopt;
}

struct FieldSpec {
    std::string name;
    FieldType type = FieldType::String;
    double min = 0.0;
    double max = 100.0;
    int length = 10;    // used by "string" fields

    std::vector<std::string> values;  // used by "enum" fields
    std::string minDate;              // used by "date" fields, ISO YYYY-MM-DD
    std::string maxDate;              // used by "date" fields, ISO YYYY-MM-DD
    int64_t minDateDays = 0;          // minDate parsed once at load time
    int64_t maxDateDays = 0;          // maxDate parsed once at load time

    std::vector<FieldSpec> fields;    // used by "object" fields (nested schema)
};

struct Config {
    std::string output;
    int count = 0;
    unsigned seed = 0;
    bool hasSeed = false;
    std::vector<FieldSpec> fields;

    static Config loadFromFile(const std::string& path);
};

// Re-reads a previously written dataset file and checks it against config:
// the file must be a JSON array with exactly config.count records, and each
// record must contain every field name declared in config.fields.
// Throws std::runtime_error on any mismatch.
void verifyDataset(const std::string& path, const Config& config);

}  // namespace ddg
